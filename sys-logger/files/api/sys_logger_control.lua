local FunctionService = require("api/FunctionService")

local Control = FunctionService:new()

local INIT_SCRIPT = "/etc/init.d/sys-logger"

local function read_line(cmd)
	local f = io.popen(cmd)
	if not f then
		return nil
	end
	local line = f:read("*l")
	f:close()
	if line == "" then
		return nil
	end
	return line
end

function Control:GET_TYPE_status()
	local pid = read_line("pidof sys-logger")
	local enabled = read_line("uci -q get sys-logger.main.enabled")

	return self:ResponseOK({
		running = pid ~= nil,
		pid = tonumber(pid),
		enabled = enabled == "1",
	})
end

local function run_init(self, cmd)
	local rc = os.execute(INIT_SCRIPT .. " " .. cmd .. " >/dev/null 2>&1")
	if rc ~= 0 then
		self:add_critical_error(100, "'" .. INIT_SCRIPT .. " " .. cmd .. "' failed", cmd)
		return self:ResponseError()
	end
	return self:ResponseOK({ result = cmd .. " done" })
end

function Control:Start()   return run_init(self, "start")   end
function Control:Stop()    return run_init(self, "stop")    end
function Control:Restart() return run_init(self, "restart") end

Control:action("start", Control.Start)
Control:action("stop", Control.Stop)
Control:action("restart", Control.Restart)

return Control
