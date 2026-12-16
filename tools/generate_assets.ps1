param(
    [string]$OutputDir = (Join-Path $PSScriptRoot "..\resources")
)

Add-Type -AssemblyName System.Drawing
$ErrorActionPreference = "Stop"

$output = [System.IO.Path]::GetFullPath($OutputDir)
New-Item -ItemType Directory -Force -Path $output | Out-Null

function New-RoundedRectPath([single]$x, [single]$y, [single]$w, [single]$h, [single]$r) {
    $path = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = $r * 2
    $path.AddArc($x, $y, $d, $d, 180, 90)
    $path.AddArc($x + $w - $d, $y, $d, $d, 270, 90)
    $path.AddArc($x + $w - $d, $y + $h - $d, $d, $d, 0, 90)
    $path.AddArc($x, $y + $h - $d, $d, $d, 90, 90)
    $path.CloseFigure()
    return $path
}

function Set-Quality($graphics) {
    $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $graphics.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $graphics.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $graphics.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
}

# ---------------------------------------------------------------- application icon
$icon256 = New-Object System.Drawing.Bitmap 256, 256
$g = [System.Drawing.Graphics]::FromImage($icon256)
Set-Quality $g
$g.Clear([System.Drawing.Color]::Transparent)

$bgPath = New-RoundedRectPath 8 8 240 240 52
$bgBrush = New-Object System.Drawing.Drawing2D.LinearGradientBrush(
    (New-Object System.Drawing.Rectangle 0, 0, 256, 256),
    [System.Drawing.Color]::FromArgb(255, 0, 192, 192),
    [System.Drawing.Color]::FromArgb(255, 0, 122, 140), 90.0)
$g.FillPath($bgBrush, $bgPath)
$borderPen = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255, 5, 80, 88)), 8
$g.DrawPath($borderPen, $bgPath)

$white = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 255, 255, 255))
$dark = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 20, 48, 54))
$noseBrush = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 255, 128, 128))
$outline = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255, 12, 70, 78)), 8
$linePen = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255, 12, 70, 78)), 6
$linePen.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
$linePen.EndCap = [System.Drawing.Drawing2D.LineCap]::Round

# ears
$leftEar = [System.Drawing.Point[]]@(
    (New-Object System.Drawing.Point 72, 112),
    (New-Object System.Drawing.Point 84, 42),
    (New-Object System.Drawing.Point 124, 88)
)
$rightEar = [System.Drawing.Point[]]@(
    (New-Object System.Drawing.Point 184, 112),
    (New-Object System.Drawing.Point 172, 42),
    (New-Object System.Drawing.Point 132, 88)
)
$g.FillPolygon($white, $leftEar)
$g.FillPolygon($white, $rightEar)

# face
$g.FillEllipse($white, 50, 78, 156, 126)
$g.DrawEllipse($outline, 50, 78, 156, 126)

# eyes
$g.FillEllipse($dark, 92, 118, 22, 28)
$g.FillEllipse($dark, 142, 118, 22, 28)
$g.FillEllipse($white, 97, 122, 7, 8)
$g.FillEllipse($white, 147, 122, 7, 8)

# nose and mouth
$nose = [System.Drawing.Point[]]@(
    (New-Object System.Drawing.Point 119, 153),
    (New-Object System.Drawing.Point 137, 153),
    (New-Object System.Drawing.Point 128, 163)
)
$g.FillPolygon($noseBrush, $nose)
$g.DrawLine($linePen, 128, 163, 128, 171)
$g.DrawArc($linePen, 108, 160, 20, 16, 0, 180)
$g.DrawArc($linePen, 128, 160, 20, 16, 0, 180)

# whiskers
$g.DrawLine($linePen, 52, 147, 86, 152)
$g.DrawLine($linePen, 52, 163, 86, 158)
$g.DrawLine($linePen, 204, 147, 170, 152)
$g.DrawLine($linePen, 204, 163, 170, 158)

$g.Dispose()
$bgBrush.Dispose()
$bgPath.Dispose()
$borderPen.Dispose()
$white.Dispose()
$dark.Dispose()
$noseBrush.Dispose()
$outline.Dispose()
$linePen.Dispose()

# Build an ICO file with PNG frames at multiple sizes.
$sizes = @(16, 24, 32, 48, 64, 128, 256)
$frames = @()
foreach ($size in $sizes) {
    $frame = New-Object System.Drawing.Bitmap $size, $size
    $fg = [System.Drawing.Graphics]::FromImage($frame)
    Set-Quality $fg
    $fg.Clear([System.Drawing.Color]::Transparent)
    $fg.DrawImage($icon256, 0, 0, $size, $size)
    $fg.Dispose()
    $ms = New-Object System.IO.MemoryStream
    $frame.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
    $frames += ,@($size, $ms.ToArray())
    $ms.Dispose()
    $frame.Dispose()
}
$icon256.Dispose()

$icoPath = Join-Path $output "app.ico"
$icoMs = New-Object System.IO.MemoryStream
$bw = New-Object System.IO.BinaryWriter $icoMs
$bw.Write([uint16]0)
$bw.Write([uint16]1)
$bw.Write([uint16]$frames.Count)
$offset = 6 + 16 * $frames.Count
foreach ($frame in $frames) {
    $size = $frame[0]
    $data = $frame[1]
    $bw.Write([byte]($(if ($size -ge 256) { 0 } else { $size })))
    $bw.Write([byte]($(if ($size -ge 256) { 0 } else { $size })))
    $bw.Write([byte]0)
    $bw.Write([byte]0)
    $bw.Write([uint16]1)
    $bw.Write([uint16]32)
    $bw.Write([uint32]$data.Length)
    $bw.Write([uint32]$offset)
    $offset += $data.Length
}
foreach ($frame in $frames) {
    $bw.Write($frame[1])
}
$bw.Flush()
[System.IO.File]::WriteAllBytes($icoPath, $icoMs.ToArray())
$bw.Dispose()
$icoMs.Dispose()

# ---------------------------------------------------------------- clock background
$clock = New-Object System.Drawing.Bitmap 474, 251, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$cg = [System.Drawing.Graphics]::FromImage($clock)
Set-Quality $cg
$cg.Clear([System.Drawing.Color]::FromArgb(0, 0, 0, 0))

$framePath = New-RoundedRectPath 8 8 458 235 36
$frameBrush = New-Object System.Drawing.Drawing2D.LinearGradientBrush(
    (New-Object System.Drawing.Rectangle 0, 0, 474, 251),
    [System.Drawing.Color]::FromArgb(255, 92, 96, 102),
    [System.Drawing.Color]::FromArgb(255, 24, 26, 30), 90.0)
$cg.FillPath($frameBrush, $framePath)
$framePen = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255, 12, 13, 15)), 4
$cg.DrawPath($framePen, $framePath)
$highlightPen = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(160, 180, 184, 190)), 2
$cg.DrawPath($highlightPen, $framePath)

$screenPath = New-RoundedRectPath 62 18 356 215 18
$screenBrush = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 18, 18, 18))
$cg.FillPath($screenBrush, $screenPath)
$screenPen = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255, 4, 4, 4)), 5
$cg.DrawPath($screenPen, $screenPath)

$detailBrush = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 70, 74, 80))
$cg.FillEllipse($detailBrush, 24, 42, 8, 8)
$slotPath = New-RoundedRectPath 25 105 8 52 4
$cg.FillPath($detailBrush, $slotPath)
$buttonBrush = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 38, 40, 44))
$buttonPen = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255, 120, 124, 130)), 2
$cg.FillEllipse($buttonBrush, 432, 114, 22, 22)
$cg.DrawEllipse($buttonPen, 432, 114, 22, 22)

# subtle screen sheen
$sheenPath = New-Object System.Drawing.Drawing2D.GraphicsPath
$sheenPath.AddPolygon([System.Drawing.Point[]]@(
    (New-Object System.Drawing.Point 62, 18),
    (New-Object System.Drawing.Point 230, 18),
    (New-Object System.Drawing.Point 140, 233),
    (New-Object System.Drawing.Point 62, 233)
))
$cg.SetClip($sheenPath)
$sheenBrush = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(18, 255, 255, 255))
$cg.FillRectangle($sheenBrush, 0, 0, 474, 251)
$cg.ResetClip()

$cg.Dispose()
$frameBrush.Dispose()
$framePath.Dispose()
$framePen.Dispose()
$highlightPen.Dispose()
$screenBrush.Dispose()
$screenPath.Dispose()
$screenPen.Dispose()
$detailBrush.Dispose()
$slotPath.Dispose()
$buttonBrush.Dispose()
$buttonPen.Dispose()
$sheenPath.Dispose()
$sheenBrush.Dispose()

$clockPath = Join-Path $output "clock_bg.png"
$clock.Save($clockPath, [System.Drawing.Imaging.ImageFormat]::Png)
$clock.Dispose()

Write-Output "Generated: $icoPath"
Write-Output "Generated: $clockPath"
