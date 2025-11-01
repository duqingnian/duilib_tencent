param(
  [Parameter(Mandatory=$true)][string]$png
)

# ----- config -----
# 实心背景颜色：改成你要的，比如 #FFFFFF（白），#1F6FEB（品牌蓝）
$Background = 'none'   # 想保持透明就改成 'none'
$SafeMargin = 4           # 视觉安全边(像素)，0~6 合理
# ------------------

$pngPath = Resolve-Path $png -ErrorAction Stop
if (-not (Get-Command magick -ErrorAction SilentlyContinue)) {
  Write-Error "ImageMagick 'magick' not found in PATH."; exit 1
}

$work = Join-Path $env:TEMP ("ico_" + [guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Path $work | Out-Null

# 1) 去白(容错1%)→裁边→缩放到(256-2*SafeMargin)→在256画布居中，并用实心背景填充
$target = 256 - 2*$SafeMargin
$base256 = Join-Path $work 'icon-256.png'
& magick @(
  $pngPath,
  '-alpha','on',
  '-fuzz','1%','-transparent','white',
  '-trim','+repage',
  '-resize', "${target}x${target}>",
  '-gravity','center',
  '-background', $Background,
  '-extent','256x256',
  $base256
)

if ($LASTEXITCODE -ne 0 -or -not (Test-Path $base256)) {
  Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue
  Write-Error "Failed to create 256x256 base."; exit 1
}

# 2) 其它尺寸
$sizes = 128,64,48,32,24,16
$outs = @()
foreach ($s in $sizes) {
  $out = Join-Path $work ("icon-$s.png")
  & magick $base256 '-resize' ("${s}x${s}") $out
  if ($LASTEXITCODE -ne 0) { Remove-Item -Recurse -Force $work; Write-Error "Resize ${s} failed."; exit 1 }
  $outs += $out
}

# 3) 合成 ICO（覆盖）
& magick @($outs + $base256) 'app.ico'
$code = $LASTEXITCODE
Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue
if ($code -eq 0 -and (Test-Path 'app.ico')) { Write-Host 'OK -> app.ico generated.'; exit 0 }
Write-Error 'Failed to generate app.ico.'; exit 1
