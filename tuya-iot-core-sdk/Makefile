include $(TOPDIR)/rules.mk

PKG_NAME:=libtuya
PKG_RELEASE:=1
PKG_VERSION:=1.0.0
PKG_SOURCE_PROTO:=git
PKG_SOURCE_URL:=https://github.com/tuya/tuya-iot-core-sdk.git
PKG_SOURCE_VERSION:=0208badefb2003d30e70b5b875395e3187c850d9

include $(INCLUDE_DIR)/package.mk

CMAKE_BINARY_SUBDIR:=build
include $(INCLUDE_DIR)/cmake.mk
PKG_INSTALL:=

define Package/libtuya
	SECTION:=libs
	CATEGORY:=Libraries
	TITLE:=Tuya SDK library that allows to interact with Tuya
endef

define Package/libtuya/install
	$(INSTALL_DIR) $(1)/usr/lib
	$(CP) $(PKG_BUILD_DIR)/build/lib/*.so $(1)/usr/lib/
endef

define Build/InstallDev
	$(INSTALL_DIR) $(1)/usr/lib
	$(CP) $(PKG_BUILD_DIR)/build/lib/*.so $(1)/usr/lib/
	$(INSTALL_DIR) $(1)/usr/include/libtuya-include
	$(CP) $(PKG_BUILD_DIR)/include/*.h $(1)/usr/include/libtuya-include
	$(CP) $(PKG_BUILD_DIR)/interface/*.h $(1)/usr/include/libtuya-include
	$(CP) $(PKG_BUILD_DIR)/utils/*.h $(1)/usr/include/libtuya-include
endef

$(eval $(call BuildPackage,libtuya))