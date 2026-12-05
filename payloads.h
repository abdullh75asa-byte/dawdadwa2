#pragma once
// @ID@ = playerId   @STR@ = نص   @FLT@ = رقم
namespace L {
    inline const char* Bootstrap = R"LUA(
_aryaOn = {}
noClipOn=false godmodeOn=false noRagOn=false superJumpOn=false stamOn=false fastOn=false
invisOn=false killAllOn=false voiceProxOn=false autoLootOn=false
_aryaOut = ""
dui = nil
function sendNotification(m, t) _aryaOut = tostring(m) end
)LUA";

    inline const char* Noclip = R"LUA(
CreateThread(function()
  while noClipOn do
    Wait(0)
    local ped = PlayerPedId()
    local ent = IsPedInAnyVehicle(ped,false) and GetVehiclePedIsUsing(ped) or ped
    FreezeEntityPosition(ent,true) SetEntityCollision(ent,false,false)
    local c = GetEntityCoords(ent) local r = GetGameplayCamRot(2)
    local h, p = math.rad(r.z), math.rad(r.x)
    local f = vector3(-math.sin(h)*math.cos(p), math.cos(h)*math.cos(p), math.sin(p))
    local rt = vector3(-f.y, f.x, 0) local m = vector3(0,0,0)
    if IsControlPressed(0,32) then m = m + f end
    if IsControlPressed(0,33) then m = m - f end
    if IsControlPressed(0,34) then m = m + rt end
    if IsControlPressed(0,35) then m = m - rt end
    if IsControlPressed(0,22) then m = m + vector3(0,0,1) end
    if IsControlPressed(0,36) then m = m - vector3(0,0,1) end
    local s = IsControlPressed(0,21) and @FLT@*5.0 or @FLT@
    SetEntityCoordsNoOffset(ent, c.x+m.x*s, c.y+m.y*s, c.z+m.z*s, true,true,true)
  end
  local ped = PlayerPedId() FreezeEntityPosition(ped,false) SetEntityCollision(ped,true,true)
end)
)LUA";

    inline const char* Godmode = R"LUA(
CreateThread(function()
  while godmodeOn do
    Wait(50) local p = PlayerPedId()
    SetEntityInvincible(p,true) SetEntityProofs(p,true,true,true,true,true,true,true,true)
    SetPedSuffersCriticalHits(p,false) SetPedArmour(p,100) SetEntityHealth(p,200)
  end
end)
)LUA";

    inline const char* TpWaypoint = R"LUA(
local b = GetFirstBlipInfoId(8)
if b ~= 0 and DoesBlipExist(b) then
  local c = GetBlipInfoIdCoord(b)
  SetEntityCoords(PlayerPedId(), c.x, c.y, c.z+1.0, false,false,false,true)
  sendNotification("Teleported",1)
else sendNotification("No waypoint",2) end
)LUA";

    inline const char* Revive = R"LUA(
SetEntityHealth(PlayerPedId(),200) SetPedArmour(PlayerPedId(),100)
ClearPedBloodDamage(PlayerPedId())
)LUA";

    inline const char* ClearTasks = R"LUA(
ClearPedTasksImmediately(PlayerPedId()) ClearPedSecondaryTask(PlayerPedId())
)LUA";

    inline const char* SpawnVehicle = R"LUA(
local h = GetHashKey("@STR@") RequestModel(h)
local t = 0 while not HasModelLoaded(h) and t < 200 do Wait(10) t = t + 1 end
if HasModelLoaded(h) then
  local p = GetEntityCoords(PlayerPedId())
  local v = CreateVehicle(h, p.x, p.y, p.z, GetEntityHeading(PlayerPedId()), true, true)
  SetEntityAsMissionEntity(v,true,true) TaskWarpPedIntoVehicle(PlayerPedId(),v,-1)
  SetVehicleEngineOn(v,true,true,false) SetModelAsNoLongerNeeded(h)
  sendNotification("Spawned",1)
end
)LUA";

    inline const char* Repair = R"LUA(
if IsPedInAnyVehicle(PlayerPedId(),false) then
  local v = GetVehiclePedIsUsing(PlayerPedId(),false)
  SetVehicleFixed(v) SetVehicleDeformationFixed(v) SetVehicleUndriveable(v,false)
  SetVehicleEngineOn(v,true,true,false)
end
)LUA";

    inline const char* GiveWeapon = R"LUA(
GiveWeaponToPed(PlayerPedId(), GetHashKey("@STR@"), 250, false, true)
)LUA";

    inline const char* ExplodeNearby = R"LUA(
for _,pid in ipairs(GetActivePlayers()) do
  if pid ~= PlayerId() then
    local p = GetPlayerPed(pid)
    if DoesEntityExist(p) then local c = GetEntityCoords(p)
      AddExplosion(c.x,c.y,c.z,2,1.0,true,false,1.0) end
  end
end
)LUA";

    inline const char* TpToPlayer = R"LUA(
local c = GetEntityCoords(GetPlayerPed(@ID@))
SetEntityCoords(PlayerPedId(), c.x, c.y, c.z, false,false,false,true)
)LUA";

    inline const char* Spectate = R"LUA(
NetworkSetInSpectatorMode(true, GetPlayerPed(@ID@))
)LUA";

    inline const char* ExplodePlayer = R"LUA(
local c = GetEntityCoords(GetPlayerPed(@ID@))
AddExplosion(c.x,c.y,c.z,2,1.0,true,false,1.0)
)LUA";

    inline const char* KillPlayer = R"LUA(
local p = GetPlayerPed(@ID@)
SetEntityHealth(p, 0)
)LUA";

    inline const char* CagePlayer = R"LUA(
local h = GetHashKey("prop_mp_barrier_02b") RequestModel(h)
while not HasModelLoaded(h) do Wait(0) end
local c = GetEntityCoords(GetPlayerPed(@ID@))
local function sp(x,y,z,hd)
  local o = CreateObject(h,x,y,z,true,true,true)
  NetworkRegisterEntityAsNetworked(o) SetEntityHeading(o,hd)
  SetEntityRotation(o,15.0,0.0,hd,2,true) FreezeEntityPosition(o,true)
end
sp(c.x,c.y+0.5,c.z+0.2,0.0) sp(c.x,c.y-0.5,c.z+0.2,180.0)
sp(c.x+0.5,c.y,c.z+0.2,90.0) sp(c.x-0.5,c.y,c.z+0.2,270.0)
)LUA";

    inline const char* StealInv = R"LUA(
TriggerServerEvent("inventory:server:OpenInventory","otherplayer",GetPlayerServerId(@ID@))
)LUA";

    inline const char* KillAll = R"LUA(
CreateThread(function()
  while killAllOn do
    Wait(120) local ped = PlayerPedId() local w = GetSelectedPedWeapon(ped)
    if w ~= 0 then
      local d = GetWeaponDamage(w)
      for _,pid in ipairs(GetActivePlayers()) do
        if pid ~= PlayerId() then
          local t = GetPlayerPed(pid)
          if DoesEntityExist(t) and not IsEntityDead(t) then
            local b = GetWorldPositionOfEntityBone(t, GetPedBoneIndex(t,31086))
            ShootSingleBulletBetweenCoords(b.x,b.y,b.z,b.x,b.y,b.z-0.1,d,true,w,ped,true,false,100.0)
          end
        end
      end
    end
  end
end)
)LUA";

    inline const char* VoiceProx = R"LUA(
CreateThread(function()
  while voiceProxOn do
    MumbleSetTalkerProximity(900000.0) NetworkSetTalkerProximity(900000.0) Wait(1500)
  end
end)
)LUA";

    inline const char* AutoLoot = R"LUA(
CreateThread(function()
  while autoLootOn do
    Wait(600) local pc = GetEntityCoords(PlayerPedId())
    for _,o in ipairs(GetGamePool("CObject")) do
      if #(pc - GetEntityCoords(o)) < 2.0 then
        local ok, net = pcall(NetworkGetNetworkIdFromEntity, o)
        if ok and net and net ~= 0 then
          TriggerServerEvent("inventory:server:OpenInventory","ground",net)
          Wait(200) TriggerServerEvent("inventory:server:LootAll")
        end
      end
    end
  end
end)
)LUA";

    // tick — بيجمع ESP وقائمة اللاعبين في نص واحد
    inline const char* Tick = R"LUA(
do
  local esp, plr = "", ""
  local mc = GetEntityCoords(PlayerPedId())
  for _,pid in ipairs(GetActivePlayers()) do
    local p = GetPlayerPed(pid)
    if pid ~= PlayerId() and DoesEntityExist(p) then
      local c = GetEntityCoords(p) local d = #(mc - c)
      plr = plr .. pid .. "|" .. (GetPlayerName(pid) or "?") .. "|" .. math.floor(d) .. ";"
      if d < 500 then
        local b = GetWorldPositionOfEntityBone(p, GetPedBoneIndex(p,31086))
        local x, y = GetScreenCoordFromWorldCoord(b.x, b.y, b.z + 0.5)
        if x then esp = esp .. string.format("%.4f,%.4f,%s,%d;", x, y, (GetPlayerName(pid) or "?"), math.floor(d)) end
      end
    end
  end
  _aryaEsp = esp _aryaPlayers = plr
end
)LUA";
}