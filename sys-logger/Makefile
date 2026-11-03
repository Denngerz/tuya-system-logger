include $(TOPDIR)/rules.mk

PKG_NAME:=sys-logger
PKG_VERSION:=1.0
PKG_RELEASE:=1
PKG_BUILD_DIR:=$(BUILD_DIR)/$(PKG_NAME)-$(PKG_VERSION)
PKG_BUILD_DEPENDS:=!USE_GLIBC:argp-standalone

include $(INCLUDE_DIR)/package.mk

define Package/sys-logger
	DEPENDS:=+libubus +libubox +libblobmsg-json +libtuya
	SECTION:=utils
	CATEGORY:=Utilities
	TITLE:=System logger that sends system info to Tuya
endef

define Package/sys-logger/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/sys-logger $(1)/usr/bin/sys-logger
endef

$(eval $(call BuildPackage,sys-logger))