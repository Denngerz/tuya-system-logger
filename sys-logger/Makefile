include $(TOPDIR)/rules.mk

PKG_NAME:=sys-logger
PKG_VERSION:=1.0
PKG_RELEASE:=1
PKG_BUILD_DEPENDS:=argp-standalone

include $(INCLUDE_DIR)/package.mk

define Package/sys-logger
        DEPENDS:=+libubus +libubox +libtuya +api-core
        SECTION:=utils
        CATEGORY:=Utilities
        TITLE:=System logger that sends system info to Tuya
endef

define Package/sys-logger/conffiles
/etc/config/sys-logger
endef

define Package/sys-logger/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/sys-logger $(1)/usr/bin/sys-logger
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) ./files/sys-logger.init $(1)/etc/init.d/sys-logger
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_CONF) ./files/sys-logger.config $(1)/etc/config/sys-logger
	$(INSTALL_DIR) $(1)/usr/lib/lua/api/services
	$(INSTALL_DATA) ./files/api/sys_logger_config.lua $(1)/usr/lib/lua/api/services/sys_logger_config.lua
	$(INSTALL_DATA) ./files/api/sys_logger_control.lua $(1)/usr/lib/lua/api/services/sys_logger_control.lua
	$(INSTALL_DIR) $(1)/usr/share/vuci/path.d
	$(INSTALL_DATA) ./files/api/sys_logger_paths.json $(1)/usr/share/vuci/path.d/sys_logger.json
	$(INSTALL_DIR) $(1)/usr/share/rpcd/acl.d
	$(INSTALL_DATA) ./files/api/sys_logger_acl.json $(1)/usr/share/rpcd/acl.d/sys_logger.json
endef

$(eval $(call BuildPackage,sys-logger))
