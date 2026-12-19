PRODUCT := Surco
PRODUCT_MACRO := SURCO
# Scrapers use the shared software surface and a cached CPU depth buffer.
PULSO_BGFX := 0
include vendor/pulso/common/mk/plugin.mk
ifneq ($(HAVE_DGL),true)
$(error A graphical DPF build is required for the Surco editor)
endif
BUILD_CXX_FLAGS += -fno-fast-math
