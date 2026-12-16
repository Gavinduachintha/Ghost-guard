
import math
import re
import time
import threading

import serial
import serial.tools.list_ports
import streamlit as st


# ============================================================
# PAGE CONFIGURATION
# ============================================================

st.set_page_config(
    page_title="PSOC Edge E84 Sensor Dashboard",
    page_icon="🧭",
    layout="wide"
)

st.title("🧭 PSOC Edge E84 Sensor Dashboard")

st.caption(
    "BMM350 Magnetometer | BMI270 IMU | SHT40 Environmental Sensor"
)


# ============================================================
# SERIAL DATA PATTERNS
# ============================================================

ANSI_ESCAPE = re.compile(r"\x1B(?:\[[0-?]*[ -/]*[@-~]|[@-_])")

NUMBER = r"([-+]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][-+]?\d+)?)"

MAG_PATTERN = re.compile(
    rf"\bMag\s+X:\s*{NUMBER}\s+Y:\s*{NUMBER}\s+Z:\s*{NUMBER}"
)

TEMP_PATTERN = re.compile(
    rf"\bTemp\s+{NUMBER}"
)

ACC_PATTERN = re.compile(
    rf"\bAccel\s+X:\s*{NUMBER}\s+Y:\s*{NUMBER}\s+Z:\s*{NUMBER}"
)

GYR_PATTERN = re.compile(
    rf"\bGyro\s+X:\s*{NUMBER}\s+Y:\s*{NUMBER}\s+Z:\s*{NUMBER}"
)

ENV_PATTERN = re.compile(
    rf"Env:\s*{NUMBER},\s*{NUMBER}"
)


# ============================================================
# SHARED SENSOR STATE
# ============================================================

def create_sensor_state():

    return {
        "mx": 0.0,
        "my": 0.0,
        "mz": 0.0,

        "mag_temp": 0.0,

        "ax": 0.0,
        "ay": 0.0,
        "az": 1.0,

        "gx": 0.0,
        "gy": 0.0,
        "gz": 0.0,

        "ambient_temp": 0.0,
        "humidity": 0.0,

        "last_update": None,
        "last_mag": None,
        "last_imu": None,
        "last_env": None,

        "connected": False,
        "error": None,

        "lock": threading.Lock()
    }


# ============================================================
# SENSOR CALCULATIONS
# ============================================================

def get_cardinal(deg):

    dirs = ["N", "NE", "E", "SE", "S", "SW", "W", "NW"]

    idx = round(deg / 45.0) % 8

    return dirs[idx]


def compute_heading(mx, my, invert_y=False):

    if invert_y:
        my = -my

    heading = math.degrees(math.atan2(my, mx))

    return (heading + 360.0) % 360.0


def compute_tilt(ax, ay, az):

    roll = math.degrees(
        math.atan2(ay, az)
    )

    pitch = math.degrees(
        math.atan2(
            -ax,
            math.sqrt(ay * ay + az * az)
        )
    )

    return roll, pitch


# ============================================================
# COMPASS SVG
# ============================================================

def render_compass_svg(heading):

    return (
        '<div style="display:flex;justify-content:center;margin:8px 0;">'

        '<svg width="240" height="240" viewBox="0 0 280 280">'

        '<circle cx="140" cy="140" r="130" '
        'fill="#111827" stroke="#374151" stroke-width="6"/>'

        '<circle cx="140" cy="140" r="115" '
        'fill="none" stroke="#1f2937" '
        'stroke-width="2" stroke-dasharray="4 4"/>'

        '<text x="140" y="34" fill="#ef4444" '
        'font-size="20" font-weight="bold" '
        'text-anchor="middle">N</text>'

        '<text x="248" y="147" fill="#e5e7eb" '
        'font-size="18" font-weight="bold" '
        'text-anchor="middle">E</text>'

        '<text x="140" y="260" fill="#e5e7eb" '
        'font-size="18" font-weight="bold" '
        'text-anchor="middle">S</text>'

        '<text x="32" y="147" fill="#e5e7eb" '
        'font-size="18" font-weight="bold" '
        'text-anchor="middle">W</text>'

        f'<g transform="rotate({heading:.1f},140,140)">'

        '<polygon points="140,38 128,140 152,140" fill="#ef4444"/>'

        '<polygon points="140,242 128,140 152,140" fill="#9ca3af"/>'

        '</g>'

        '<circle cx="140" cy="140" r="10" '
        'fill="#f9fafb" stroke="#111827" stroke-width="3"/>'

        '</svg>'
        '</div>'
    )


# ============================================================
# SPIRIT LEVEL SVG
# ============================================================

def render_level_svg(roll, pitch, max_deg=30.0):

    cx, cy = 140.0, 140.0
    max_radius = 105.0

    dx = max(-max_deg, min(max_deg, roll))
    dy = max(-max_deg, min(max_deg, pitch))

    dx = dx / max_deg * max_radius
    dy = dy / max_deg * max_radius

    dist = math.hypot(dx, dy)

    if dist > max_radius:
        dx *= max_radius / dist
        dy *= max_radius / dist

    dot_x = cx + dx
    dot_y = cy + dy

    total_tilt = math.hypot(roll, pitch)

    is_level = total_tilt <= 1.5

    dot_color = "#10b981" if is_level else "#f59e0b"
    ring_color = "#10b981" if is_level else "#374151"

    return (
        '<div style="display:flex;justify-content:center;margin:8px 0;">'

        '<svg width="240" height="240" viewBox="0 0 280 280">'

        f'<circle cx="140" cy="140" r="130" fill="#111827" '
        f'stroke="{ring_color}" stroke-width="6"/>'

        '<circle cx="140" cy="140" r="105" '
        'fill="none" stroke="#1f2937" stroke-width="1.5"/>'

        '<circle cx="140" cy="140" r="70" '
        'fill="none" stroke="#1f2937" '
        'stroke-width="1.5" stroke-dasharray="4 4"/>'

        '<circle cx="140" cy="140" r="35" '
        'fill="none" stroke="#1f2937" '
        'stroke-width="1.5" stroke-dasharray="4 4"/>'

        '<circle cx="140" cy="140" r="16" '
        'fill="none" stroke="#4b5563" stroke-width="2"/>'

        '<line x1="20" y1="140" x2="260" y2="140" '
        'stroke="#374151" stroke-width="1"/>'

        '<line x1="140" y1="20" x2="140" y2="260" '
        'stroke="#374151" stroke-width="1"/>'

        f'<circle cx="{dot_x:.1f}" cy="{dot_y:.1f}" r="12" '
        f'fill="{dot_color}" stroke="#f9fafb" stroke-width="2.5"/>'

        '</svg>'
        '</div>'
    )


# ============================================================
# GYROSCOPE BARS
# ============================================================

def render_gyro_bars(gx, gy, gz, max_dps=250.0):

    axes = [
        ("Gyro X (Roll)", gx, "#ef4444"),
        ("Gyro Y (Pitch)", gy, "#3b82f6"),
        ("Gyro Z (Yaw)", gz, "#10b981")
    ]

    rows = []

    for label, val, color in axes:

        clamped = max(-max_dps, min(max_dps, val))

        pct = abs(clamped) / max_dps * 50.0

        left = 50.0 if clamped >= 0 else 50.0 - pct

        rows.append(
            f'<div style="margin-bottom:10px;">'

            f'<div style="display:flex;justify-content:space-between;'
            f'font-size:13px;color:#e5e7eb;margin-bottom:3px;">'

            f'<span>{label}</span>'
            f'<span><b>{val:+.2f} °/s</b></span>'

            '</div>'

            '<div style="position:relative;width:100%;height:14px;'
            'background:#1f2937;border-radius:7px;overflow:hidden;">'

            '<div style="position:absolute;left:50%;top:0;bottom:0;'
            'width:2px;background:#6b7280;z-index:2;"></div>'

            f'<div style="position:absolute;left:{left:.1f}%;'
            f'width:{pct:.1f}%;top:0;bottom:0;'
            f'background:{color};"></div>'

            '</div>'
            '</div>'
        )

    return (
        '<div style="background:#111827;padding:14px;'
        'border-radius:12px;border:1px solid #374151;">'
        + "".join(rows)
        + '</div>'
    )


# ============================================================
# SERIAL READER THREAD
# ============================================================

def serial_reader(port, baud, state, stop_event):

    try:

        with serial.Serial(
            port,
            baud,
            timeout=0.5
        ) as ser:

            ser.reset_input_buffer()

            with state["lock"]:
                state["connected"] = True
                state["error"] = None

            while not stop_event.is_set():

                line = ser.readline().decode(
                    "utf-8",
                    errors="ignore"
                )
                line = ANSI_ESCAPE.sub("", line).strip()

                if not line:
                    continue

                now = time.time()

                with state["lock"]:

                    # ----------------------------------------
                    # BMM350 MAGNETOMETER
                    # ----------------------------------------

                    m = MAG_PATTERN.search(line)

                    if m:

                        state["mx"] = float(m.group(1))
                        state["my"] = float(m.group(2))
                        state["mz"] = float(m.group(3))

                        state["last_mag"] = now
                        state["last_update"] = now

                        continue

                    # ----------------------------------------
                    # BMM350 DIE TEMPERATURE
                    # ----------------------------------------

                    m = TEMP_PATTERN.search(line)

                    if m:

                        state["mag_temp"] = float(m.group(1))

                        state["last_mag"] = now
                        state["last_update"] = now

                        continue

                    # ----------------------------------------
                    # BMI270 ACCELEROMETER
                    # ----------------------------------------

                    m = ACC_PATTERN.search(line)

                    if m:

                        state["ax"] = float(m.group(1))
                        state["ay"] = float(m.group(2))
                        state["az"] = float(m.group(3))

                        state["last_imu"] = now
                        state["last_update"] = now

                        continue

                    # ----------------------------------------
                    # BMI270 GYROSCOPE
                    # ----------------------------------------

                    m = GYR_PATTERN.search(line)

                    if m:

                        state["gx"] = float(m.group(1))
                        state["gy"] = float(m.group(2))
                        state["gz"] = float(m.group(3))

                        state["last_imu"] = now
                        state["last_update"] = now

                        continue

                    # ----------------------------------------
                    # SHT40 ENVIRONMENTAL SENSOR
                    # ----------------------------------------

                    m = ENV_PATTERN.search(line)

                    if m:

                        state["ambient_temp"] = float(m.group(1))
                        state["humidity"] = float(m.group(2))

                        state["last_env"] = now
                        state["last_update"] = now

                        continue

    except (serial.SerialException, OSError) as e:

        with state["lock"]:
            state["error"] = str(e)

    except Exception as e:

        with state["lock"]:
            state["error"] = f"Unexpected error: {e}"

    finally:

        with state["lock"]:
            state["connected"] = False


# ============================================================
# STREAMLIT SESSION STATE
# ============================================================

if "sensor_state" not in st.session_state:

    st.session_state.sensor_state = create_sensor_state()

if "serial_thread" not in st.session_state:

    st.session_state.serial_thread = None

if "stop_event" not in st.session_state:

    st.session_state.stop_event = None

if "stream_config" not in st.session_state:

    st.session_state.stream_config = None


# ============================================================
# SIDEBAR
# ============================================================

with st.sidebar:

    st.header("Serial Connection")

    ports = [
        p.device
        for p in serial.tools.list_ports.comports()
    ]

    selected_port = st.selectbox(
        "COM Port",
        ports if ports else ["No ports found"]
    )

    baud_rate = st.selectbox(
        "Baud Rate",
        [115200, 921600, 9600],
        index=0
    )

    st.header("Magnetometer Calibration")

    st.caption(
        "Firmware already applies hard-iron offsets. "
        "Keep these at zero unless applying an additional correction."
    )

    offset_x = st.number_input(
        "Additional Offset X (µT)",
        value=0.0,
        step=1.0
    )

    offset_y = st.number_input(
        "Additional Offset Y (µT)",
        value=0.0,
        step=1.0
    )

    invert_y = st.checkbox(
        "Invert Mag Y-Axis",
        value=False
    )

    st.header("Display Ranges")

    gyro_scale = st.slider(
        "Gyro Bar Full-Scale (±°/s)",
        min_value=50,
        max_value=2000,
        value=250,
        step=50
    )

    st.divider()

    connect = st.toggle(
        "Connect & Stream",
        value=False
    )


# ============================================================
# START / STOP SERIAL CONNECTION
# ============================================================

state = st.session_state.sensor_state

config = (selected_port, baud_rate)

if connect:

    if not ports or selected_port == "No ports found":

        st.error("No COM port detected.")

    else:

        if (
            st.session_state.serial_thread is None
            or not st.session_state.serial_thread.is_alive()
            or st.session_state.stream_config != config
        ):

            # Stop an existing reader if settings changed.
            old_event = st.session_state.stop_event

            if old_event is not None:
                old_event.set()

            old_thread = st.session_state.serial_thread

            if old_thread is not None and old_thread.is_alive():
                old_thread.join(timeout=1.0)

            # Reset sensor state for new connection.
            with state["lock"]:

                for key, value in create_sensor_state().items():

                    if key != "lock":
                        state[key] = value

            stop_event = threading.Event()

            thread = threading.Thread(
                target=serial_reader,
                args=(
                    selected_port,
                    baud_rate,
                    state,
                    stop_event
                ),
                daemon=True
            )

            st.session_state.stop_event = stop_event
            st.session_state.serial_thread = thread
            st.session_state.stream_config = config

            thread.start()

else:

    if st.session_state.stop_event is not None:

        st.session_state.stop_event.set()

        thread = st.session_state.serial_thread

        if thread is not None and thread.is_alive():
            thread.join(timeout=1.0)

        st.session_state.stop_event = None
        st.session_state.serial_thread = None
        st.session_state.stream_config = None


# ============================================================
# DASHBOARD REFRESH
# ============================================================

@st.fragment(run_every="200ms")
def render_dashboard():

    with state["lock"]:

        data = {
            key: value
            for key, value in state.items()
            if key != "lock"
        }

    # --------------------------------------------------------
    # CONNECTION STATUS
    # --------------------------------------------------------

    if data["connected"]:

        st.success(
            f"Connected to {selected_port} at {baud_rate} baud"
        )

    elif data["error"]:

        st.error(
            f"Serial connection error: {data['error']}"
        )

    elif connect:

        st.warning("Connecting to PSoC Edge E84...")

    else:

        st.info("Streaming stopped. Enable Connect & Stream to begin.")

    # --------------------------------------------------------
    # SENSOR DATA
    # --------------------------------------------------------

    mx = data["mx"] - offset_x
    my = data["my"] - offset_y
    mz = data["mz"]

    heading = compute_heading(
        mx,
        my,
        invert_y
    )

    magnitude = math.sqrt(
        mx**2 + my**2 + mz**2
    )

    ax = data["ax"]
    ay = data["ay"]
    az = data["az"]

    gx = data["gx"]
    gy = data["gy"]
    gz = data["gz"]

    roll, pitch = compute_tilt(ax, ay, az)

    total_tilt = math.hypot(roll, pitch)

    # --------------------------------------------------------
    # MAIN DASHBOARD
    # --------------------------------------------------------

    col_comp, col_lvl, col_gyr = st.columns(
        [1, 1, 1.15]
    )

    with col_comp:

        st.subheader("🧭 Compass (BMM350)")

        st.markdown(
            render_compass_svg(heading),
            unsafe_allow_html=True
        )

        m1, m2 = st.columns(2)

        m1.metric(
            "Heading",
            f"{heading:.1f}° ({get_cardinal(heading)})"
        )

        m2.metric(
            "Magnetic Field",
            f"{magnitude:.1f} µT"
        )

        st.metric(
            "BMM350 Die Temperature",
            f"{data['mag_temp']:.2f} °C"
        )

    with col_lvl:

        st.subheader("📐 Spirit Level (BMI270)")

        st.markdown(
            render_level_svg(roll, pitch),
            unsafe_allow_html=True
        )

        l1, l2 = st.columns(2)

        l1.metric(
            "Roll / Pitch",
            f"{roll:+.1f}° / {pitch:+.1f}°"
        )

        l2.metric(
            "Level Status",
            "LEVEL ✅"
            if total_tilt <= 1.5
            else f"Tilted ({total_tilt:.1f}°)"
        )

        st.metric(
            "Acceleration (X, Y, Z)",
            f"{ax:+.2f}, {ay:+.2f}, {az:+.2f} g"
        )

    with col_gyr:

        st.subheader("🔄 Gyroscope (BMI270)")

        st.markdown(
            render_gyro_bars(
                gx,
                gy,
                gz,
                float(gyro_scale)
            ),
            unsafe_allow_html=True
        )

        spin_rate = math.sqrt(
            gx**2 + gy**2 + gz**2
        )

        st.metric(
            "Total Angular Rate",
            f"{spin_rate:.2f} °/s"
        )

        st.metric(
            "Gyroscope Z (Yaw Rate)",
            f"{gz:+.2f} °/s"
        )

    # --------------------------------------------------------
    # ENVIRONMENTAL MONITORING
    # --------------------------------------------------------

    st.divider()

    st.subheader("🌡️ Environmental Monitoring (SHT40)")

    env1, env2, env3 = st.columns(3)

    env1.metric(
        "Ambient Temperature",
        f"{data['ambient_temp']:.2f} °C"
    )

    env2.metric(
        "Relative Humidity",
        f"{data['humidity']:.2f} %RH"
    )

    if data["last_env"] is not None:

        env_age = time.time() - data["last_env"]

        env3.metric(
            "Last SHT40 Update",
            f"{env_age:.1f} seconds ago"
        )

    else:

        env3.metric(
            "Last SHT40 Update",
            "Waiting for data"
        )

    # --------------------------------------------------------
    # SENSOR UPDATE STATUS
    # --------------------------------------------------------

    st.divider()

    st.subheader("Sensor Communication Status")

    status1, status2, status3 = st.columns(3)

    now = time.time()

    def sensor_status(timestamp):

        if timestamp is None:
            return "Waiting"

        age = now - timestamp

        if age < 2:
            return "Active"

        return f"Stale ({age:.1f}s)"

    status1.write(
        f"**BMM350:** {sensor_status(data['last_mag'])}"
    )

    status2.write(
        f"**BMI270:** {sensor_status(data['last_imu'])}"
    )

    status3.write(
        f"**SHT40:** {sensor_status(data['last_env'])}"
    )

    # --------------------------------------------------------
    # RAW SENSOR DATA
    # --------------------------------------------------------

    with st.expander("Raw Sensor Data"):

        st.write(
            f"Mag: ({data['mx']:.2f}, "
            f"{data['my']:.2f}, {data['mz']:.2f}) µT"
        )

        st.write(
            f"BMM350 Temp: {data['mag_temp']:.2f} °C"
        )

        st.write(
            f"Acc: ({ax:.3f}, {ay:.3f}, {az:.3f}) g"
        )

        st.write(
            f"Gyr: ({gx:.2f}, {gy:.2f}, {gz:.2f}) °/s"
        )

        st.write(
            f"SHT40: {data['ambient_temp']:.2f} °C, "
            f"{data['humidity']:.2f} %RH"
        )


# ============================================================
# RUN DASHBOARD
# ============================================================

render_dashboard()
