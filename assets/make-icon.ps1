# Convert the supplied PNG into a Windows ICO at common taskbar and Explorer sizes.
Add-Type -AssemblyName System.Drawing
$img=[Drawing.Bitmap]::new("$PSScriptRoot\icon.png")
$sizes=16,20,24,32,40,48,64,96,128,256
$buf=[IO.MemoryStream]::new()
$writer=[IO.BinaryWriter]::new($buf)
$writer.Write([uint16]0);$writer.Write([uint16]1);$writer.Write([uint16]$sizes.Count)
$pos=6+16*$sizes.Count
$chunks=@()
foreach($n in $sizes){
    $b=[Drawing.Bitmap]::new($n,$n,[Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g=[Drawing.Graphics]::FromImage($b)
    $g.InterpolationMode=[Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $g.PixelOffsetMode=[Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $g.DrawImage($img,0,0,$n,$n)
    $g.Dispose()
    $s=[IO.MemoryStream]::new()
    $b.Save($s,[Drawing.Imaging.ImageFormat]::Png)
    $writer.Write([byte]($n%256));$writer.Write([byte]($n%256))
    $writer.Write([uint16]0);$writer.Write([uint16]1);$writer.Write([uint16]32)
    $writer.Write([uint32]$s.Length);$writer.Write([uint32]$pos)
    $pos+=$s.Length
    $chunks+=,$s.ToArray()
    $b.Dispose();$s.Dispose()
}
foreach($chunk in $chunks){$writer.Write([byte[]]$chunk)}
[IO.File]::WriteAllBytes("$PSScriptRoot\followcam.ico",$buf.ToArray())
$img.Dispose();$writer.Dispose();$buf.Dispose()
