-- FCP DESY: apre out/compat-sissy.rpp (salvato con FCP SISSY 1.0.0) con DESY installata e scrive in out/compat-apri.txt
-- quale plugin REAPER ha caricato e i valori di Target e Range (devono essere -9 e 8 dB).
-- Uso: REAPER -newinst -nosplash tests/daw/out/compat-sissy.rpp tests/daw/compat-apri.lua  (oppure aprire il progetto e lanciare lo script)
-- Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
local dir = ({reaper.get_action_context()})[2]:match("^(.*)/")
local out = dir .. "/out"
reaper.Main_openProject("noprompt:" .. out .. "/compat-sissy.rpp")
local log = io.open(out .. "/compat-apri.txt", "w")
for t = 0, reaper.CountTracks(0) - 1 do
  local tr = reaper.GetTrack(0, t)
  for fx = 0, reaper.TrackFX_GetCount(tr) - 1 do
    local _, fxn = reaper.TrackFX_GetFXName(tr, fx, "")
    local np = reaper.TrackFX_GetNumParams(tr, fx)
    local s = "traccia " .. (t + 1) .. ": " .. fxn .. " parametri=" .. np
    for i = 0, np - 1 do
      local _, name = reaper.TrackFX_GetParamName(tr, fx, i, "")
      if name == "Target" or name == "Range" then
        local _, txt = reaper.TrackFX_GetFormattedParamValue(tr, fx, i, "")
        s = s .. " " .. name .. "=" .. txt
      end
    end
    log:write(s .. "\n")
  end
end
log:close()
reaper.Main_OnCommand(40004, 0)
