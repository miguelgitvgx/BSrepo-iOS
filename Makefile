ARCHS = arm64 arm64e
TARGET = iphone:clang:latest:14.0

TWEAK_NAME = BSDodge
BSDodge_FILES = src/Tweak.mm src/Menu.mm
BSDodge_CCFLAGS = -fobjc-arc -std=c++17 -I$(THEOS_PROJECT_DIR)/src
BSDodge_FRAMEWORKS = UIKit Foundation QuartzCore
BSDodge_LDFLAGS = -undefined dynamic_lookup
BSDodge_USE_SUBSTRATE = 0

include $(THEOS)/makefiles/common.mk
include $(THEOS_MAKE_PATH)/tweak.mk
