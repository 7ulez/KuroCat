# Aufruf aus einem Claude-Code-Hook: claude-notify.ps1 done | input | activity
param([ValidateSet('done','input','activity')][string]$Event = 'done')
$dir = Join-Path $env:APPDATA 'KuroCat'
New-Item -ItemType Directory -Force $dir | Out-Null
if ($Event -ne 'activity') {
    [IO.File]::WriteAllText((Join-Path $dir 'notify.txt'), $Event)
    return
}
# Zuerst Claudes letzten Zwischentext aus dem Sitzungsprotokoll zeigen (bleibt lokal).
[Console]::InputEncoding = [Text.Encoding]::UTF8
$data = [Console]::In.ReadToEnd() | ConvertFrom-Json
$tool = $data.tool_name
$target = Join-Path $dir 'activity.txt'
$seen = Join-Path $dir 'last-said.txt'
if ($data.transcript_path -and (Test-Path -LiteralPath $data.transcript_path)) {
    $text = $null
    foreach ($line in Get-Content -LiteralPath $data.transcript_path -Tail 30 -Encoding UTF8) {
        try { $entry = $line | ConvertFrom-Json } catch { continue }
        if ($entry.type -ne 'assistant' -or $entry.isSidechain) { continue }
        foreach ($block in $entry.message.content) { if ($block.type -eq 'text') { $text = $block.text } }
    }
    if ($text) {
        $text = ($text -replace '[*`#>|]', '' -replace '\[([^\]]*)\]\([^)]*\)', '$1' -replace '\s+', ' ').Trim()
        if ($text.Length -gt 160) { $text = $text.Substring(0, 157) + '...' }
        $old = if (Test-Path $seen) { [IO.File]::ReadAllText($seen) }
        if ($text -and $text -cne $old) {
            [IO.File]::WriteAllText($seen, $text)
            [IO.File]::WriteAllText($target, "say:$text")
            return
        }
    }
}
$kind = switch -Regex ($tool) {
    '^(Read)$'                   { 'read'; break }
    '^(Edit|Write|NotebookEdit)$' { 'write'; break }
    '^(Bash|PowerShell)$'        { 'run'; break }
    '^(Grep|Glob)$'              { 'search'; break }
    '^(WebSearch|WebFetch)$'     { 'web'; break }
    '^(Agent|Task)$'             { 'agent'; break }
    default                      { 'other' }
}
[IO.File]::WriteAllText((Join-Path $dir 'activity.txt'), $kind)
