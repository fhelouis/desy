-- FCP DESY: prova di compatibilita' con i progetti della 1.0.0 (FCP SISSY). Con SISSY ancora installata crea un progetto
-- con SISSY VST3 e AU, Target -9 dB e Range 8 dB, lo salva in out/compat-sissy.rpp ed esce.
-- Uso: REAPER -newinst -nosplash -new tests/daw/compat-crea.lua ; poi installare DESY e lanciare compat-apri.lua
-- Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
local dir = ({reaper.get_action_context()})[2]:match("^(.*)/")
local out = dir .. "/out"
local log = io.open(out .. "/compat-crea.txt", "w")
local function L(s) log:write(s .. "\n"); log:flush() end
local function set(tr, fx, want)
  for i = 0, reaper.TrackFX_GetNumParams(tr, fx) - 1 do
    local _, name = reaper.TrackFX_GetParamName(tr, fx, i, "")
    local v = want[name]
    if v then
      local lo, hi = 0, 1
      for _ = 1, 40 do
        local mid = (lo + hi) / 2
        reaper.TrackFX_SetParamNormalized(tr, fx, i, mid)
        local _, txt = reaper.TrackFX_GetFormattedParamValue(tr, fx, i, "")
        local x = tonumber((txt:gsub(",", "."):match("[-%d%.]+"))) or 0
        if x < v then lo = mid else hi = mid end
      end
      local _, txt = reaper.TrackFX_GetFormattedParamValue(tr, fx, i, "")
      L(name .. " = " .. txt)
    end
  end
end
for k, name in ipairs({"VST3:FCP SISSY (FCP Plugins)", "AU:FCP SISSY (FCP Plugins)"}) do
  reaper.InsertTrackAtIndex(k - 1, true)
  local tr = reaper.GetTrack(0, k - 1)
  local fx = reaper.TrackFX_AddByName(tr, name, false, -1)
  local _, fxn = reaper.TrackFX_GetFXName(tr, fx, "")
  L(name .. " fx=" .. fx .. " " .. fxn)
  if fx >= 0 then set(tr, fx, { ["Target"] = -9, ["Range"] = 8 }) end
end
log:close()
reaper.Main_SaveProjectEx(0, out .. "/compat-sissy.rpp", 0)
reaper.Main_OnCommand(40004, 0)
