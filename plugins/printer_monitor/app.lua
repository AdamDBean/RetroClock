-- @name 3D Printer Monitor
-- @desc Polls up to 4 OctoPrint / Moonraker / PrusaLink printers async and alerts on finish

local slots = {}
local curSlot = 1
local pendingSlot = 0
local lastState = {}

local function loadSlots()
  for i = 1, 4 do
    local raw = app.get("s" .. i, "")
    local en, nm, typ, ip = string.match(raw, "^([^|]*)|([^|]*)|([^|]*)|(.*)$")
    slots[i] = {
      en = (en == "1"),
      name = (nm and nm ~= "" and nm) or ("PRINTER " .. i),
      typ = (typ and typ ~= "" and typ) or "moonraker",
      ip = ip or "",
      state = "Off",
      prog = 0,
      file = ""
    }
    lastState[i] = ""
  end
end

local function pubAll()
  local parts = {}
  local anyPrint = false
  local summary = "Idle"
  for i = 1, 4 do
    local s = slots[i]
    if s.en and s.state == "Printing" then
      anyPrint = true
      summary = s.name .. " " .. tostring(math.floor(s.prog + 0.5)) .. "%"
    end
    parts[#parts + 1] = string.format(
      '{"en":%s,"name":%q,"typ":%q,"ip":%q,"state":%q,"prog":%.1f,"file":%q}',
      s.en and "true" or "false", s.name, s.typ, s.ip, s.state, s.prog, s.file
    )
  end
  app.pub("[" .. table.concat(parts, ",") .. "]")
  if anyPrint then app.status(summary) else app.status("Printers: ready") end
end

local function pollNext()
  if pendingSlot ~= 0 then return end
  for tries = 0, 3 do
    local idx = ((curSlot - 1 + tries) % 4) + 1
    local s = slots[idx]
    if s.en and s.ip ~= "" then
      curSlot = (idx % 4) + 1
      pendingSlot = idx
      local url = "http://" .. s.ip .. (s.typ == "moonraker"
        and "/printer/objects/query?print_stats&display_status"
        or (s.typ == "prusalink" and "/api/v1/status" or "/api/job"))
      if not net.httpGetAsync(url, "onPrinterReply") then pendingSlot = 0 end
      return
    end
  end
end

function onPrinterReply(code, body)
  local idx = pendingSlot
  pendingSlot = 0
  if idx < 1 or idx > 4 then return end
  local s = slots[idx]
  if code ~= 200 or not body then
    s.state = "Offline"
    pubAll()
    return
  end
  local st = "Idle"
  local prog = 0
  local fn = ""
  if s.typ == "moonraker" then
    local rs = string.lower(tostring(json.get(body, "result.status.print_stats.state") or "standby"))
    if rs == "printing" or rs == "paused" then
      st = (rs == "paused") and "Paused" or "Printing"
      prog = (tonumber(json.get(body, "result.status.display_status.progress")) or 0) * 100
      fn = tostring(json.get(body, "result.status.print_stats.filename") or "")
    elseif rs == "complete" then st = "Complete"; prog = 100
    elseif rs == "error" then st = "Error" end
  elseif s.typ == "prusalink" then
    local rs = string.upper(tostring(json.get(body, "printer.state") or "IDLE"))
    if rs == "PRINTING" or rs == "PAUSED" then
      st = (rs == "PAUSED") and "Paused" or "Printing"
      prog = tonumber(json.get(body, "job.progress")) or 0
    elseif rs == "FINISHED" then st = "Complete"; prog = 100
    elseif rs == "ERROR" then st = "Error" end
  else
    local rs = string.lower(tostring(json.get(body, "state") or "operational"))
    if string.find(rs, "printing", 1, true) then
      st = "Printing"
      prog = tonumber(json.get(body, "progress.completion")) or 0
      fn = tostring(json.get(body, "job.file.name") or "")
    elseif string.find(rs, "error", 1, true) then st = "Error" end
  end

  local prev = lastState[idx]
  lastState[idx] = st
  s.state = st; s.prog = prog; s.file = fn
  if prev ~= "" and prev ~= st then
    if st == "Printing" and prev == "Idle" then clock.scroll(s.name .. " STARTED!", 40)
    elseif st == "Complete" or (prev == "Printing" and st == "Idle") then clock.scroll(s.name .. " COMPLETE!", 40)
    elseif st == "Error" then clock.scroll(s.name .. " ERROR!", 40) end
  end
  pubAll()
end

function onInit()
  loadSlots()
  pubAll()
  app.every(6)
end

function onTick() pollNext() end

function onTrigger()
  local lines = {}
  for i = 1, 4 do
    local s = slots[i]
    if s.en then
      lines[#lines + 1] = s.name .. ": " .. (s.state == "Printing" and (tostring(math.floor(s.prog + 0.5)) .. "%") or s.state)
    end
  end
  clock.scroll(#lines > 0 and table.concat(lines, "  |  ") or "NO PRINTERS SET", 42)
end

function onMessage(payload)
  if payload == "poll" then pendingSlot = 0; pollNext(); return end
  local i, en, nm, typ, ip = string.match(payload, "^save|(%d)|([01])|([^|]*)|([^|]*)|(.*)$")
  i = tonumber(i)
  if i and i >= 1 and i <= 4 then
    app.set("s" .. i, en .. "|" .. nm .. "|" .. typ .. "|" .. ip)
    loadSlots()
    pubAll()
  end
end

function onTap(pin) onTrigger() end
