include ../common.mk

APPNAME=proj_cm33_ns
VERBOSE=

COMPONENTS+=BMM350_I3C
DISABLE_COMPONENTS=

CORE=CM33
CORE_NAME=CM33_0

# Exclude RTOS and unused middleware folders (must be BEFORE start.mk)
CY_IGNORE+=$(CY_GETLIBS_SHARED_PATH)/mtb_shared/abstraction-rtos
CY_IGNORE+=$(CY_GETLIBS_SHARED_PATH)/mtb_shared/clib-support
CY_IGNORE+=$(CY_GETLIBS_SHARED_PATH)/mtb_shared/freertos
CY_IGNORE+=$(CY_GETLIBS_SHARED_PATH)/mtb_shared/tf-psa-crypto
CY_IGNORE+=$(CY_GETLIBS_SHARED_PATH)/mtb_shared/cy-mbedtls-acceleration
CY_IGNORE+=$(CY_GETLIBS_SHARED_PATH)/mtb_shared/wifi-host-driver
CY_IGNORE+=$(CY_GETLIBS_SHARED_PATH)/mtb_shared/wifi-resources
CY_IGNORE+=$(CY_GETLIBS_SHARED_PATH)/mtb_shared/wifi-connection-manager
CY_IGNORE+=$(CY_GETLIBS_SHARED_PATH)/mtb_shared/connectivity-utilities
CY_IGNORE+=$(CY_GETLIBS_SHARED_PATH)/mtb_shared/bt-fw-mur-cyw55513
CY_IGNORE+=$(CY_GETLIBS_SHARED_PATH)/mtb_shared/lwip
CY_IGNORE+=$(CY_GETLIBS_SHARED_PATH)/mtb_shared/mbedtls

SOURCES+=
INCLUDES+=
DEFINES+=CY_RETARGET_IO_CONVERT_LF_TO_CRLF

VFP_SELECT+=
CFLAGS+=
CXXFLAGS+=
ASFLAGS+=
LDFLAGS+=-u _printf_float
LDLIBS+=
LINKER_SCRIPT=
POSTBUILD=

CY_APP_PATH=
CY_GETLIBS_SHARED_PATH=../..
CY_GETLIBS_SHARED_NAME=mtb_shared

include $(CY_TOOLS_DIR)/make/start.mk

PREBUILD=$(SEARCH_sensor-orientation-bmm350)/COMPONENT_BMM350_I3C/bmm350_fix.bash "$(SEARCH_BMM350_SensorAPI)/bmm350.c"
