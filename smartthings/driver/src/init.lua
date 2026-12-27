local Driver = require "st.matter.driver"
local cap = require "st.capabilities"
local thermostat = require("st.matter.clusters").Thermostat
local attr = thermostat.attributes
local temp, heat = cap.temperatureMeasurement, cap.thermostatHeatingSetpoint
local names = {"main","zone2","zone3","zone4","zone5"}
local mappings = setmetatable({}, {__mode="k"})

local function initialize(_,device)
  mappings[device] = nil
  local eps = device:get_endpoints(thermostat.ID)
  if not eps or #eps ~= 5 then return end
  table.sort(eps)
  local byId,byName = {},{}
  for i,ep in ipairs(eps) do
    if ep <= 0 or byId[ep] then return end
    byId[ep],byName[names[i]] = names[i],ep
  end
  mappings[device] = byName
  device:set_component_to_endpoint_fn(function(_,component) return byName[component] end)
  device:set_endpoint_to_component_fn(function(_,ep) return byId[ep] end)
  device:subscribe()
end

local function refresh(_,device)
  if not mappings[device] then return end
  device:send(attr.LocalTemperature:read(device))
  device:send(attr.OccupiedHeatingSetpoint:read(device))
end

local function report(event)
  return function(_,device,ib)
    local map = mappings[device]
    if not map then return end
    local raw = ib.data.value
    if type(raw) ~= "number" or raw < -27315 or raw > 32767 then return end
    for _,ep in pairs(map) do
      if ep == ib.endpoint_id then
        device:emit_event_for_endpoint(ep,event({value=raw/100,unit="C"}))
        return
      end
    end
  end
end

local function setpoint(_,device,cmd)
  local map = mappings[device]
  local ep = map and map[cmd.component]
  local c = cmd.args.setpoint
  if ep and type(c)=="number" and c>=7 and c<=28 then
    device:send(attr.OccupiedHeatingSetpoint:write(device,ep,math.floor(c*100+0.5)))
  end
end

local function configure(driver,device)
  initialize(driver,device)
  refresh(driver,device)
end

Driver("golvvarme-five",{
  lifecycle_handlers={init=initialize,added=refresh,doConfigure=configure,driverSwitched=configure},
  supported_capabilities={temp,heat,cap.refresh},
  subscribed_attributes={
    [temp.ID]={attr.LocalTemperature},
    [heat.ID]={attr.OccupiedHeatingSetpoint}
  },
  matter_handlers={attr={
    [thermostat.ID]={
      [attr.LocalTemperature.ID]=report(temp.temperature),
      [attr.OccupiedHeatingSetpoint.ID]=report(heat.heatingSetpoint)
    }
  }},
  capability_handlers={
    [heat.ID]={[heat.commands.setHeatingSetpoint.NAME]=setpoint},
    [cap.refresh.ID]={[cap.refresh.commands.refresh.NAME]=refresh}
  }
}):run()
