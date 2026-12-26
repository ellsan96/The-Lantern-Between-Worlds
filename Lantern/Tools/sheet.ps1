# Puts pictures side by side: sheet.ps1 folder pattern out columns width
param([string]$Dir,[string]$Pat,[string]$Out,[int]$Cols=2,[int]$W=960)
Add-Type -AssemblyName System.Drawing
$f=Get-ChildItem $Dir -Filter $Pat | Sort-Object Name; $H=[int]($W*9/16); $rows=[math]::Ceiling($f.Count/$Cols)
$b=New-Object Drawing.Bitmap ($Cols*$W),($rows*$H); $g=[Drawing.Graphics]::FromImage($b); $g.InterpolationMode='HighQualityBicubic'; $i=0
foreach($x in $f){ $im=[Drawing.Image]::FromFile($x.FullName); $X0=($i%$Cols)*$W; $Y0=[math]::Floor($i/$Cols)*$H; $g.DrawImage($im,$X0,$Y0,$W,$H); $g.DrawString($x.BaseName,(New-Object Drawing.Font 'Arial',14),[Drawing.Brushes]::Red,$X0+8,$Y0+$H-30); $im.Dispose(); $i++ }
$b.Save($Out,[Drawing.Imaging.ImageFormat]::Jpeg)
