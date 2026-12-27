<#
.SYNOPSIS
  Forepaw 集成测试：以 --no-pointer --headless 模式启动应用，验证 HTTP API、MCP、stdio 桥接与优雅退出。

.DESCRIPTION
  不触碰系统光标、不装托盘/热键/鼠标钩子，所有状态写入独立的临时数据目录。
  用法：pwsh -File tests\integration.ps1 [-Exe <Forepaw.exe>] [-KeepData]
#>
[CmdletBinding()]
param(
  [string]$Exe = "",
  [switch]$KeepData
)

$ErrorActionPreference = "Stop"
Set-StrictMode -Version 2.0

$root = Split-Path -Parent $PSScriptRoot
if (-not $Exe) { $Exe = Join-Path $root "dist\Forepaw.exe" }
if (-not (Test-Path -LiteralPath $Exe)) { throw "Forepaw.exe not found: $Exe (run build.ps1 first)" }
$Exe = (Resolve-Path -LiteralPath $Exe).Path

$tmp = Join-Path ([IO.Path]::GetTempPath()) ("forepaw_it_" + [Guid]::NewGuid().ToString("N").Substring(0, 8))
New-Item -ItemType Directory -Force -Path $tmp | Out-Null

$script:passed = 0
$script:failed = 0
function Check([bool]$cond, [string]$name) {
  if ($cond) { $script:passed++; Write-Host "  [PASS] $name" -ForegroundColor DarkGreen }
  else { $script:failed++; Write-Host "  [FAIL] $name" -ForegroundColor Red }
}

$utf8 = New-Object System.Text.UTF8Encoding($false)
$respFile = Join-Path $tmp "_resp.txt"
$bodyFile = Join-Path $tmp "_body.json"

# A declarative test plugin, created before launch: exercises plugin loading,
# rule effects and the behavior-event pipeline end to end.
$pluginDir = Join-Path $tmp "plugins\it-plugin"
New-Item -ItemType Directory -Force -Path $pluginDir | Out-Null
$pluginJson = @'
{"id":"it-plugin","name":"IT Plugin","rules":[
  {"on":"pet","say":"插件生效啦","saySec":2.0},
  {"on":"companion.done","say":"搞定啦","action":"roll","actionSec":0.4}
]}
'@
[IO.File]::WriteAllText((Join-Path $pluginDir "plugin.json"), $pluginJson, $utf8)

function Api {
  param([string]$Method, [int]$Port, [string]$Path, [string]$Body = $null, [bool]$Header = $true)
  $a = @("-s", "-o", $respFile, "-w", "%{http_code}", "-X", $Method, "--max-time", "8")
  if ($Header) { $a += @("-H", "X-Forepaw-Client: 1") }
  if ($null -ne $Body) {
    [IO.File]::WriteAllText($bodyFile, $Body, $utf8)
    $a += @("--data-binary", "@$bodyFile")
  }
  $a += "http://127.0.0.1:$Port$Path"
  $code = & curl.exe @a
  $text = ""
  if (Test-Path -LiteralPath $respFile) { $text = [IO.File]::ReadAllText($respFile, [Text.Encoding]::UTF8) }
  $json = $null
  if ($text) { try { $json = $text | ConvertFrom-Json } catch { } }
  return [pscustomobject]@{ Status = [int]$code; Text = $text; Json = $json }
}

$proc = $null
try {
  Write-Host "==> Launching headless instance (data dir: $tmp)"
  $proc = Start-Process -FilePath $Exe -ArgumentList @("--no-pointer", "--headless", "--silent", "--data-dir", $tmp) -PassThru
  $serverJson = Join-Path $tmp "server.json"
  $deadline = (Get-Date).AddSeconds(8)
  while (-not (Test-Path -LiteralPath $serverJson) -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 100 }
  if (-not (Test-Path -LiteralPath $serverJson)) { throw "server.json was not created within 8s (app exited: $($proc.HasExited))" }
  $port = [int](Get-Content -LiteralPath $serverJson -Raw | ConvertFrom-Json).port
  Check ($port -ge 27531 -and $port -le 27551) "server.json port in range ($port)"

  # ---- health & auth --------------------------------------------------------
  $r = Api GET $port "/health" $null $false
  Check ($r.Status -eq 200 -and $r.Json.name -eq "Forepaw") "/health answers without header"
  $r = Api GET $port "/v1/status" $null $false
  Check ($r.Status -eq 403) "/v1/status without X-Forepaw-Client is 403"
  $r = Api POST $port "/mcp" '{"jsonrpc":"2.0","id":1,"method":"ping"}' $false
  Check ($r.Status -eq 403) "/mcp without header is 403"

  # ---- status ---------------------------------------------------------------
  $r = Api GET $port "/v1/status"
  Check ($r.Status -eq 200 -and $r.Json.ok -eq $true) "/v1/status ok"
  Check ($r.Json.name -eq "Forepaw" -and $r.Json.version -eq "1.0.0") "status name/version"
  Check ($r.Json.skin -eq "qianqian" -and $r.Json.skinsCount -eq 6) "default skin qianqian, 6 skins"
  Check ($r.Json.cursorEnabled -eq $false -and $r.Json.cursorReplaced -eq $false) "--no-pointer keeps cursor untouched"
  Check ($r.Json.endpoints.mcp -match "/mcp$") "status advertises endpoints"
  Check ($r.Json.config.size -eq "m" -and $r.Json.config.showMarker -eq $true) "default config values"

  # ---- actions --------------------------------------------------------------
  $r = Api POST $port "/v1/action" '{"action":"roll"}'
  Check ($r.Status -eq 200 -and $r.Json.ok -eq $true -and $r.Json.anim -eq "roll") "/v1/action roll"
  Start-Sleep -Milliseconds 120
  $s = (Api GET $port "/v1/status").Json
  Check ($s.anim -eq "roll") "status anim reflects roll while playing"
  $r = Api POST $port "/v1/action" '{"action":"sleep","duration":5}'
  Check ($r.Status -eq 200 -and $r.Json.anim -eq "sleep") "/v1/action sleep hold"
  Start-Sleep -Milliseconds 120
  $s = (Api GET $port "/v1/status").Json
  Check ($s.anim -eq "sleep") "status anim reflects held sleep"
  $r = Api POST $port "/v1/action" '{"action":"dance"}'
  Check ($r.Status -eq 400 -and $r.Json.ok -eq $false -and $r.Json.error -match "unknown action") "unknown action rejected"
  $r = Api POST $port "/v1/action" 'not-json'
  Check ($r.Status -eq 400) "malformed JSON body rejected"

  # ---- say / companion --------------------------------------------------------
  $r = Api POST $port "/v1/say" '{"text":"你好呀，我是前前","duration":4}'
  Check ($r.Status -eq 200 -and $r.Json.ok -eq $true -and $r.Json.text -eq "你好呀，我是前前") "/v1/say utf-8 text"
  $r = Api POST $port "/v1/say" '{"text":"   "}'
  Check ($r.Status -eq 400) "empty say rejected"
  $r = Api POST $port "/v1/companion" '{"state":"thinking","text":"让我想想"}'
  Check ($r.Status -eq 200 -and $r.Json.state -eq "thinking") "/v1/companion thinking"
  Start-Sleep -Milliseconds 150
  $s = (Api GET $port "/v1/status").Json
  Check ($s.companion -eq "thinking") "status companion == thinking"
  $r = Api POST $port "/v1/companion" '{"state":"done","text":"搞定啦"}'
  Check ($r.Status -eq 200 -and $r.Json.ok -eq $true) "/v1/companion done"
  $r = Api POST $port "/v1/companion" '{"state":"flying"}'
  Check ($r.Status -eq 400 -and $r.Json.error -match "idle\|thinking") "invalid companion state rejected"
  $r = Api POST $port "/v1/companion" '{"state":"idle"}'
  Check ($r.Status -eq 200) "/v1/companion idle"
  $r = Api POST $port "/v1/pet" '{}'
  Check ($r.Status -eq 404) "unknown route is 404"

  # ---- skins ----------------------------------------------------------------
  $r = Api GET $port "/v1/skins"
  Check ($r.Status -eq 200 -and $r.Json.skins.Count -eq 6) "/v1/skins lists 6 builtin skins"
  $r = Api POST $port "/v1/skins/select" '{"id":"lanlan"}'
  Check ($r.Status -eq 200 -and $r.Json.skin -eq "lanlan") "/v1/skins/select lanlan"
  $s = (Api GET $port "/v1/status").Json
  Check ($s.skin -eq "lanlan" -and $s.skinName -match "蓝蓝") "status reflects new skin"
  $r = Api POST $port "/v1/skins/select" '{"id":"nope"}'
  Check ($r.Status -eq 400 -and $r.Json.error -match "unknown skin") "unknown skin rejected"
  $r = Api POST $port "/v1/skins/reload" '{}'
  Check ($r.Status -eq 200 -and $r.Json.ok -eq $true) "/v1/skins/reload ok"

  # ---- config ---------------------------------------------------------------
  $r = Api POST $port "/v1/config" '{"size":"xl","showMarker":false,"sounds":true}'
  Check ($r.Status -eq 200 -and $r.Json.size -eq "xl" -and $r.Json.showMarker -eq $false -and $r.Json.sounds -eq $true) "/v1/config partial update"
  $s = (Api GET $port "/v1/status").Json
  Check ($s.size -eq "xl" -and $s.scale -eq 1.5 -and $s.config.sounds -eq $true) "status reflects config changes"
  $r = Api POST $port "/v1/config" '{"size":"giant"}'
  Check ($r.Status -eq 400 -and $r.Json.error -match "s\|m\|l\|xl") "invalid size rejected"
  $r = Api POST $port "/v1/config" '{"sounds":"yes"}'
  Check ($r.Status -eq 400 -and $r.Json.error -match "boolean") "non-boolean rejected"
  $r = Api POST $port "/v1/config" '{"sleepAfterSec":9999}'
  Check ($r.Status -eq 200 -and $r.Json.sleepAfterSec -eq 600) "sleepAfterSec clamped to 600"
  $r = Api POST $port "/v1/config" '{"skin":"juzi","size":"m","showMarker":true,"sounds":false,"sleepAfterSec":12}'
  Check ($r.Status -eq 200 -and $r.Json.skin -eq "juzi") "config can switch skin too"
  $saved = Get-Content -LiteralPath (Join-Path $tmp "config.json") -Raw | ConvertFrom-Json
  Check ($saved.skin -eq "juzi" -and $saved.size -eq "m") "config persisted to disk"

  # ---- pause / events ---------------------------------------------------------
  $r = Api POST $port "/v1/pause" '{"paused":true}'
  Check ($r.Status -eq 200 -and $r.Json.paused -eq $true) "/v1/pause true"
  $s = (Api GET $port "/v1/status").Json
  Check ($s.paused -eq $true) "status paused"
  $r = Api POST $port "/v1/pause" '{"paused":false}'
  Check ($r.Status -eq 200 -and $r.Json.paused -eq $false) "/v1/pause false"
  $r = Api GET $port "/v1/events"
  $names = @($r.Json.events | ForEach-Object { $_.event })
  Check ($names -contains "skin.changed" -and $names -contains "pause" -and $names -contains "resume") "/v1/events records skin/pause/resume"
  Check ($r.Json.events.Count -le 80 -and $r.Json.events.Count -gt 0) "event log bounded"

  # ---- plugins & event pipeline ------------------------------------------------
  $r = Api GET $port "/v1/plugins"
  Check ($r.Status -eq 200 -and @($r.Json.plugins | Where-Object { $_.id -eq "it-plugin" }).Count -eq 1 -and $r.Json.warnings.Count -eq 0) "custom plugin loaded from data dir"
  $r = Api POST $port "/v1/action" '{"action":"pet"}'
  Check ($r.Status -eq 200) "pet action accepted"
  Start-Sleep -Milliseconds 250
  $s = (Api GET $port "/v1/status").Json
  Check ($s.bubble -eq "插件生效啦") "plugin rule fired on pet (bubble)"
  $r = Api POST $port "/v1/companion" '{"state":"done","text":"完成啦"}'
  Start-Sleep -Milliseconds 250
  $s = (Api GET $port "/v1/status").Json
  Check ($s.anim -eq "roll" -and $s.bubble -eq "搞定啦" -and $s.companion -eq "idle") "plugin rule fired on companion.done, state back to idle"
  $ev = @((Api GET $port "/v1/events").Json.events)
  $names = @($ev | ForEach-Object { $_.event })
  Check ($names -contains "action" -and $names -contains "pet" -and $names -contains "companion.done") "event log records action/pet/companion.done"
  Check (@($ev | Where-Object { $_.event -eq "plugin.effect" -and $_.plugin -eq "it-plugin" }).Count -ge 2) "event log records plugin.effect with plugin id"

  # ---- MCP over HTTP ----------------------------------------------------------
  $r = Api POST $port "/mcp" '{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-03-26"}}'
  Check ($r.Status -eq 200 -and $r.Json.result.protocolVersion -eq "2025-03-26") "MCP initialize"
  Check ($r.Json.result.serverInfo.name -eq "forepaw") "MCP serverInfo.name == forepaw"
  $r = Api POST $port "/mcp" '{"jsonrpc":"2.0","id":2,"method":"tools/list"}'
  $toolNames = @($r.Json.result.tools | ForEach-Object { $_.name })
  Check ($toolNames.Count -eq 8) "MCP tools/list returns 8 tools"
  foreach ($t in @("forepaw_status", "forepaw_action", "forepaw_say", "forepaw_companion", "forepaw_skin", "forepaw_skins", "forepaw_config", "forepaw_pause")) {
    Check ($toolNames -contains $t) "MCP tool present: $t"
  }
  $r = Api POST $port "/mcp" '{"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"forepaw_action","arguments":{"action":"meow"}}}'
  Check ($r.Status -eq 200 -and $r.Json.result.isError -eq $false -and $r.Json.result.structuredContent.ok -eq $true) "MCP tools/call forepaw_action meow"
  $r = Api POST $port "/mcp" '{"jsonrpc":"2.0","id":4,"method":"tools/call","params":{"name":"forepaw_skin","arguments":{"id":"sanhua"}}}'
  Check ($r.Json.result.isError -eq $false -and $r.Json.result.structuredContent.skin -eq "sanhua") "MCP tools/call forepaw_skin sanhua"
  $r = Api POST $port "/mcp" '{"jsonrpc":"2.0","id":5,"method":"tools/call","params":{"name":"forepaw_config","arguments":{"size":"l"}}}'
  Check ($r.Json.result.isError -eq $false) "MCP tools/call forepaw_config size=l"
  $s = (Api GET $port "/v1/status").Json
  Check ($s.skin -eq "sanhua" -and $s.size -eq "l") "MCP calls reached the running app"
  $r = Api POST $port "/mcp" '{"jsonrpc":"2.0","id":6,"method":"tools/call","params":{"name":"forepaw_nope","arguments":{}}}'
  Check ($r.Json.error.code -eq -32602) "MCP unknown tool -> JSON-RPC error -32602"
  $r = Api POST $port "/mcp" '{"jsonrpc":"2.0","method":"notifications/initialized"}'
  Check ($r.Status -eq 202) "MCP notification -> 202 empty"
  $r = Api POST $port "/mcp" '{broken json'
  Check ($r.Status -eq 200 -and $r.Json.error.code -eq -32700) "MCP parse error -> -32700"
  $r = Api POST $port "/mcp" '{"jsonrpc":"2.0","id":7,"method":"bogus/method"}'
  Check ($r.Json.error.code -eq -32601) "MCP unknown method -> -32601"
  $r = Api GET $port "/mcp"
  Check ($r.Status -eq 405) "GET /mcp -> 405"
  $r = Api POST $port "/mcp" '[{"jsonrpc":"2.0","id":10,"method":"ping"},{"jsonrpc":"2.0","method":"notifications/x"}]'
  Check ($r.Status -eq 200 -and $r.Json.Count -eq 1 -and $r.Json[0].id -eq 10) "MCP batch drops notifications"

  # ---- stdio bridge -------------------------------------------------------------
  Write-Host "  -- testing Forepaw.exe --mcp stdio bridge"
  $psi = New-Object System.Diagnostics.ProcessStartInfo
  $psi.FileName = $Exe
  $psi.Arguments = "--mcp"
  $psi.UseShellExecute = $false
  $psi.RedirectStandardInput = $true
  $psi.RedirectStandardOutput = $true
  $psi.RedirectStandardError = $true
  $psi.CreateNoWindow = $true
  $psi.EnvironmentVariables["FOREPAW_DATA_DIR"] = $tmp
  $bridge = [System.Diagnostics.Process]::Start($psi)
  $lines = @(
    '{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-03-26"}}'
    '{"jsonrpc":"2.0","method":"notifications/initialized"}'
    '{"jsonrpc":"2.0","id":2,"method":"tools/list"}'
    '{"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"forepaw_status","arguments":{}}}'
  )
  foreach ($l in $lines) { $bridge.StandardInput.WriteLine($l) }
  $bridge.StandardInput.Close()
  $stdout = $bridge.StandardOutput.ReadToEnd()
  $bridge.WaitForExit(6000) | Out-Null
  if (-not $bridge.HasExited) { try { $bridge.Kill() } catch { } }
  $outLines = @($stdout -split "`r?`n" | Where-Object { $_.Trim() })
  Check ($outLines.Count -ge 3) "stdio bridge produced 3 responses (got $($outLines.Count))"
  $b1 = $null; $b2 = $null; $b3 = $null
  try { $b1 = $outLines[0] | ConvertFrom-Json } catch { }
  try { $b2 = $outLines[1] | ConvertFrom-Json } catch { }
  try { $b3 = $outLines[2] | ConvertFrom-Json } catch { }
  Check ($b1 -and $b1.id -eq 1 -and $b1.result.serverInfo.name -eq "forepaw") "stdio initialize forwarded to live app"
  Check ($b2 -and $b2.id -eq 2 -and @($b2.result.tools).Count -eq 8) "stdio tools/list forwarded to live app"
  Check ($b3 -and $b3.id -eq 3 -and $b3.result.isError -eq $false) "stdio tools/call forwarded to live app"

  # ---- quit & cleanup -------------------------------------------------------------
  $r = Api POST $port "/v1/action" '{"action":"quit"}'
  Check ($r.Status -eq 200 -and $r.Json.ok -eq $true) "/v1/action quit"
  $exited = $proc.WaitForExit(5000)
  Check $exited "process exits after quit"
  Check (-not (Test-Path -LiteralPath $serverJson)) "server.json removed on shutdown"
  $after = Api GET $port "/health" $null $false
  Check ($after.Status -eq 0) "port is closed after exit"
} finally {
  if ($proc -and -not $proc.HasExited) { try { $proc.Kill() } catch { } }
  if (-not $KeepData) { Remove-Item -Recurse -Force -LiteralPath $tmp -ErrorAction SilentlyContinue }
  else { Write-Host "  data kept at: $tmp" }
}

Write-Host ""
Write-Host ("Integration result: {0} passed, {1} failed" -f $script:passed, $script:failed) -ForegroundColor $(if ($script:failed -eq 0) { "Green" } else { "Red" })
if ($script:failed -ne 0) { exit 1 }
exit 0