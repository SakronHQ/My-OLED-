param(
  [string]$HostAddr = "oled.local",
  [ValidateSet("np","sys","screen")][string]$Mode = "np"
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing, System.Windows.Forms, System.Net.Http
$http = [System.Net.Http.HttpClient]::new()
$http.Timeout = [TimeSpan]::FromSeconds(8)
$base = "http://$HostAddr"

function Send-Update([string]$Path, [byte[]]$Bytes) {
  $form = $null
  $response = $null
  try {
    if ($null -eq $Bytes) {
      $response = $http.GetAsync($base + $Path).GetAwaiter().GetResult()
    } else {
      $form = [System.Net.Http.MultipartFormDataContent]::new()
      $part = [System.Net.Http.ByteArrayContent]::new($Bytes)
      $part.Headers.ContentDisposition = [System.Net.Http.Headers.ContentDispositionHeaderValue]::Parse('form-data; name="file"; filename="pixels.bin"')
      $form.Add($part)
      $response = $http.PostAsync($base + $Path, $form).GetAwaiter().GetResult()
    }
    if ($Path -eq '/live' -and [int]$response.StatusCode -eq 409) {
      return $false
    }
    [void]$response.EnsureSuccessStatusCode()
    return $true
  } finally {
    if ($response) { $response.Dispose() }
    if ($form) { $form.Dispose() }
  }
}

function Pack-Bitmap($Bitmap, [int]$Prefix = 0) {
  $stride = [int][Math]::Ceiling($Bitmap.Width / 8)
  $bits = [byte[]]::new($Prefix + $stride * $Bitmap.Height)
  if ($Prefix) { $bits[0] = 1; $bits[1] = 100 }
  for ($y = 0; $y -lt $Bitmap.Height; $y++) {
    for ($x = 0; $x -lt $Bitmap.Width; $x++) {
      $c = $Bitmap.GetPixel($x, $y)
      if ((0.299*$c.R + 0.587*$c.G + 0.114*$c.B) -ge 110) {
        $i = $Prefix + $y*$stride + ($x -shr 3)
        $bits[$i] = $bits[$i] -bor (1 -shl ($x -band 7))
      }
    }
  }
  return ,$bits
}

function Get-ScreenFrame {
  $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
  $bmp = [System.Drawing.Bitmap]::new($b.Width, $b.Height)
  $small = [System.Drawing.Bitmap]::new(128, 64)
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $sg = [System.Drawing.Graphics]::FromImage($small)
  try {
    $g.CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size)
    $sg.DrawImage($bmp, 0, 0, 128, 64)
    return ,(Pack-Bitmap $small 3)
  } finally { $sg.Dispose(); $g.Dispose(); $small.Dispose(); $bmp.Dispose() }
}

function Send-Track([string]$Title, [string]$Artist) {
  if (($Title + $Artist) -notmatch '[^\x20-\x7E]') {
    [void](Send-Update ("/np?bg=1&t=" + [uri]::EscapeDataString($Title) + "&a=" + [uri]::EscapeDataString($Artist)))
    return
  }
  # Windows shapes Bengali and other scripts before pixels go to the board.
  $font = [System.Drawing.Font]::new('Nirmala UI', 15, [System.Drawing.GraphicsUnit]::Pixel)
  $size = [System.Drawing.Size]::new(32767, 36)
  $flags = [System.Windows.Forms.TextFormatFlags]'SingleLine,NoPadding,NoPrefix,EndEllipsis'
  $bmp = $null
  $g = $null
  try {
    $width = 1
    foreach ($line in @($Title, $Artist)) {
      $w = [System.Windows.Forms.TextRenderer]::MeasureText($line, $font, $size, $flags).Width
      $width = [Math]::Max($width, $w + 2)
    }
    $width = [Math]::Min(1024, $width)
    $bmp = [System.Drawing.Bitmap]::new($width, 36)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.Clear([System.Drawing.Color]::Black)
    $y = 0
    foreach ($line in @($Title, $Artist)) {
      $rect = [System.Drawing.Rectangle]::new(1, $y, $width - 1, 18)
      [System.Windows.Forms.TextRenderer]::DrawText($g, $line, $font, $rect, [System.Drawing.Color]::White, $flags)
      $y += 18
    }
    [void](Send-Update "/raster?kind=media&w=$width&bg=1" (Pack-Bitmap $bmp))
  } finally {
    if ($g) { $g.Dispose() }
    if ($bmp) { $bmp.Dispose() }
    $font.Dispose()
  }
}

$selected = $false
$lastTrack = $null
$lastSent = [datetime]::MinValue
$manager = $null
$deviceMode = @{np='media'; sys='sys'; screen='live'}[$Mode]
try {
  while ($true) {
    try {
      if (!$selected) {
        [void](Send-Update "/mode?m=$deviceMode")
        $selected = $true
      }
      if ($Mode -eq 'screen') {
        if (!(Send-Update '/live' (Get-ScreenFrame))) { break }
        Start-Sleep -Milliseconds 120
        continue
      }
      if ($Mode -eq 'sys') {
        $cpu = [int](Get-CimInstance Win32_Processor | Measure-Object -Property LoadPercentage -Average).Average
        $os = Get-CimInstance Win32_OperatingSystem
        $ram = [int](100 * ($os.TotalVisibleMemorySize - $os.FreePhysicalMemory) / $os.TotalVisibleMemorySize)
        [void](Send-Update "/sys?c=$cpu&r=$ram")
      }
      if (!$manager) {
        Add-Type -AssemblyName System.Runtime.WindowsRuntime
        $asTask = ([System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object {
          $_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1'
        } | Select-Object -First 1)
        $mgrType = [Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager, Windows.Media.Control, ContentType=WindowsRuntime]
        $manager = $asTask.MakeGenericMethod($mgrType).Invoke($null, @($mgrType::RequestAsync())).GetAwaiter().GetResult()
      }
      $s = $manager.GetCurrentSession()
      $title = $artist = ''
      if ($s -and $s.GetPlaybackInfo().PlaybackStatus -eq 'Playing') {
        $op = $s.TryGetMediaPropertiesAsync()
        $propsType = [Windows.Media.Control.GlobalSystemMediaTransportControlsSessionMediaProperties, Windows.Media.Control, ContentType=WindowsRuntime]
        $info = $asTask.MakeGenericMethod($propsType).Invoke($null, @($op)).GetAwaiter().GetResult()
        $title = $info.Title
        $artist = $info.Artist
      }
      $key = "$title$([char]0)$artist"
      if ($key -cne $lastTrack -or ([datetime]::UtcNow - $lastSent).TotalSeconds -ge 60) {
        Send-Track $title $artist
        $lastTrack = $key
        $lastSent = [datetime]::UtcNow
      }
    } catch {
      Write-Warning $_.Exception.GetBaseException().Message
    }
    Start-Sleep -Seconds 2
  }
} finally { $http.Dispose() }
