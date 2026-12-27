local function attribute(id)
  return {ID=id,read=function()return "read" end,
    write=function(_,device,ep,value)return {ep,value} end}
end
local function event(t)return t.value end
local temp,heat=attribute(0),attribute(18)
package.loaded["st.matter.clusters"]={Thermostat={ID=513,attributes={
  LocalTemperature=temp,OccupiedHeatingSetpoint=heat}}}
package.loaded["st.capabilities"]={
  temperatureMeasurement={ID="temp",temperature=event},
  thermostatHeatingSetpoint={ID="heat",heatingSetpoint=event,commands={setHeatingSetpoint={NAME="set"}}},
  refresh={ID="refresh",commands={refresh={NAME="refresh"}}}}
local config
package.loaded["st.matter.driver"]=function(_,c) config=c;return {run=function()end} end
dofile("driver/src/init.lua")
local d={endpoints={7,5,9,1,2},events={},writes={}}
function d:get_endpoints()return self.endpoints end
function d:set_component_to_endpoint_fn(f)self.ep=f end
function d:set_endpoint_to_component_fn(f)self.comp=f end
function d:subscribe()end
function d:send(w)table.insert(self.writes,w)end
function d:emit_event_for_endpoint(id,v)self.events[self:comp(id)]=v end
config.lifecycle_handlers.init(nil,d)
local function set(component,v)
 config.capability_handlers.heat.set(nil,d,{component=component,args={setpoint=v}})
end
for i,ep in ipairs({1,2,5,7,9}) do
 local comp=i==1 and "main" or "zone"..i
 assert(d:ep(comp)==ep)
 config.matter_handlers.attr[513][0](nil,d,{endpoint_id=ep,data={value=1800+i*100}})
 assert(d.events[comp]==18+i)
 set(comp,19+i)
 assert(d.writes[i][1]==ep and d.writes[i][2]==1900+i*100)
end
set("other",20);set("main",29);set("zone2",6)
d.endpoints={1,2,3,4}
config.lifecycle_handlers.init(nil,d)
set("main",21)
assert(#d.writes==5)
print("5 endpoints OK")
