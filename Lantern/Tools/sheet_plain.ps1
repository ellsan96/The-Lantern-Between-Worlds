param([string]$Dir,[string]$Out,[int]$Cols=2,[int]$W=960)
Add-Type -AssemblyName System.Drawing
$f=@(Get-ChildItem $Dir -Filter *.png | Sort-Object Name); $H=[int]($W*9/16); $rows=[int][math]::Ceiling($f.Count/$Cols)
$b=New-Object Drawing.Bitmap ($Cols*$W),($rows*$H); $g=[Drawing.Graphics]::FromImage($b); $g.InterpolationMode='HighQualityBicubic'; $i=0
foreach($x in $f){ $im=[Drawing.Image]::FromFile($x.FullName); $g.DrawImage($im,($i%$Cols)*$W,[int][math]::Floor($i/$Cols)*$H,$W,$H); $im.Dispose(); $i++ }
$b.Save($Out,[Drawing.Imaging.ImageFormat]::Jpeg)
