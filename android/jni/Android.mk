# Two libraries: SDL2 (window, touch, pads, sound) and main (Living Grid itself). android/build.sh sets LG_ROOT and LG_DEPS.
include $(LG_DEPS)/SDL2/Android.mk

# evolve.c goes on its own, so that every note it plays also comes through grid_voice() in main.c (the same trick as in build.sh)
LOCAL_PATH := $(LG_ROOT)
E_ := $(LG_ROOT)/src/engine
include $(CLEAR_VARS)
LOCAL_MODULE := evolve
LOCAL_SRC_FILES := $(E_)/evolve.c
LOCAL_CFLAGS := -O3 -ffast-math -w -D_GNU_SOURCE -Deng_voice=grid_voice
include $(BUILD_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := main
LOCAL_SRC_FILES := $(LG_ROOT)/src/main.c $(addprefix $(E_)/, engine.c glitch.c song.c oldskool.c still.c x0x/rx_acid.c x0x/rx_math.c)
LOCAL_C_INCLUDES := $(LG_DEPS)/inc $(LG_DEPS)/inc/SDL2
LOCAL_CFLAGS := -O3 -ffast-math -w -D_GNU_SOURCE $(if $(LG_PLAY),-DPLAY_=1)
LOCAL_STATIC_LIBRARIES := evolve
LOCAL_SHARED_LIBRARIES := SDL2
LOCAL_LDLIBS := -llog -lm -ldl -landroid
LOCAL_LDFLAGS := -Wl,-z,max-page-size=16384
include $(BUILD_SHARED_LIBRARY)
