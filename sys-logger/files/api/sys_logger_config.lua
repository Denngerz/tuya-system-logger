local ConfigService = require("api/ConfigService")

local SysLogger = ConfigService:new({
	delete = false,
	create = false,
})

local Main = SysLogger:section(
	"sys-logger",
	"sys-logger"
)
Main:make_primary()

	local opt_enabled = Main:option("enabled")
		function opt_enabso led:validate(value)
			return self.dt:is_bool(value)
		end

	local opt_device_id = Main:option("device_id")
		opt_device_id.maxlength = 63

	local opt_product_id = Main:option("product_id")
		opt_product_id.maxlength = 63

	local opt_secret = Main:option("device_secret")
		opt_secret.maxlength = 63
		function opt_secret:get()
			return nil
		end

function SysLogger:PUT_after_commit_hook()
	os.execute("/etc/init.d/sys-logger restart >/dev/null 2>&1")
end

return SysLogger
