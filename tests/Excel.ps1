param([string]$Mode="Probe", [int]$Seconds=13)
$ErrorActionPreference="Stop"
$root=Split-Path $PSScriptRoot
. "$PSScriptRoot\Probe.ps1"
$before=@(Get-Process EXCEL -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Id)
$xl=New-Object -ComObject Excel.Application
$excelId=0
[void][Probe]::GetWindowThreadProcessId([intptr]$xl.Hwnd,[ref]$excelId)
if(!$excelId -or $before -contains $excelId -or $xl.Workbooks.Count){throw 'Expected a separate empty Excel process'}
try {
    $book=$xl.Workbooks.Add(-4167)
    $sheet=$book.Worksheets.Item(1)
    $xl.WindowState=-4143
    $xl.Width=800
    $xl.Height=570
    $xl.Left=60
    $xl.Top=80
    $sheet.Range('A1:G250').Value2='Test 123'
    $sheet.Range('A1:G250').ColumnWidth=13
    $colors='FFFFFF','000000','D4D4D4','FFFF00','C6EFCE','FFC7CE','0000FF'
    for($i=0;$i -lt 7;$i++){
        $letter=[char](65+$i)
        $color=[Convert]::ToInt32($colors[$i],16)
        $sheet.Range("${letter}1:${letter}250").Interior.Color=(($color -band 255)*65536+($color -band 65280)+($color -shr 16))
    }
    $sheet.Range('B1:B250').Font.Color=16777215
    if($Mode -eq 'Preview'){
        $sheet.Range('A1:G250').Clear()
        $sheet.Range('A1:G8').ColumnWidth=16
        $sheet.Range('A1:G8').RowHeight=23
        $sheet.Range('A1:G8').VerticalAlignment=-4108
        $sheet.Range('A1:E1').Font.Bold=$true
        $sheet.Range('A1:E1').Interior.Color=0xE2EFDA
        $table=@(
            @('Month','Target','Actual','Variance','Status'),
            @('January',1240,1260,20,'On track'),
            @('February',1370,1140,-230,'Below target'),
            @('March',1200,1180,-20,'Review'),
            @('April',1440,1510,70,'On track'),
            @('May',1650,1720,70,'On track'),
            @('June',1700,1700,0,'On target')
        )
        for($row=0;$row -lt $table.Count;$row++){
            for($col=0;$col -lt 5;$col++){
                $sheet.Cells.Item($row+1,$col+1).Value2=[string]$table[$row][$col]
            }
        }
        $sheet.Range('E2').Interior.Color=0xCEEFC6
        $sheet.Range('E5:E6').Interior.Color=0xCEEFC6
        $sheet.Range('E3').Interior.Color=0xCEC7FF
        $sheet.Range('E4').Interior.Color=0x00FFFF
        $sheet.Range('D3').Font.Color=255
        $sheet.Range('A2').Font.Color=0xff0000
        $sheet.Range('C5').Select()
    }
    $xl.Visible=$true
    Start-Sleep -Milliseconds 650
    [Probe]::Walk([Probe]::GetTopWindow(0),0)
    if($Mode -ne 'Probe'){ . "$PSScriptRoot\Exercise.ps1" }
} finally {
    if($book){$book.Close($false)}
    if(!$xl.Workbooks.Count){$xl.Quit()}
    [void][Runtime.InteropServices.Marshal]::ReleaseComObject($xl)
}
