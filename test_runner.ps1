# test_runner.ps1 - Automated test runner for CMS (PowerShell)
# Usage: Run this script in the project folder where cms.exe exists.

Write-Host "CMS automated test runner"

# reset DB to initial snapshot
Copy-Item -Force -Path .\TeamX-CMS.initial.txt -Destination .\TeamX-CMS.txt

$exe = Join-Path -Path (Get-Location) -ChildPath 'cms.exe'
if (-not (Test-Path $exe)) { Write-Host "Executable not found: $exe"; exit 2 }

$script:results = @()

function Invoke-CMS([string]$inputText) {
    # run cms.exe with the provided multiline input and return array of output lines
    $tmpOut = New-TemporaryFile
    $inputText | & $exe 2>&1 | Tee-Object -FilePath $tmpOut | Out-Null
    $lines = Get-Content $tmpOut
    Remove-Item $tmpOut -ErrorAction SilentlyContinue
    return ,$lines
}

function IndexOfLine([string[]]$lines, [string]$substr) {
    for ($i=0; $i -lt $lines.Length; $i++) {
        if ($lines[$i] -like "*$substr*") { return $i }
    }
    return -1
}

function AssertContains([string[]]$lines, [string]$substr) {
    return (IndexOfLine $lines $substr) -ge 0
}

function Invoke-Test([string]$name, [string]$cmds, [scriptblock]$check) {
    Write-Host "Running: $name"
    $lines = Invoke-CMS $cmds
    $ok = & $check $lines
    $script:results += [pscustomobject]@{ Test = $name; Passed = $ok }
    if ($ok) { Write-Host "  PASS" -ForegroundColor Green } else { Write-Host "  FAIL" -ForegroundColor Red }
}

# Test 1: OPEN and basic SHOW ALL
 $cmds = @"
OPEN TeamX-CMS.txt
SHOW ALL
EXIT
"@
Invoke-Test "OPEN and SHOW ALL" $cmds { param($lines)
    return (AssertContains $lines "Opened 'TeamX-CMS.txt' with 3 records.") -and (AssertContains $lines "ID | Name | Programme | Mark") -and (AssertContains $lines "1001 | Alice Johnson")
}

# Test 2: SHOW ALL SORT BY MARK DESC -> ensure ordering Carol, Alice, Bob
 $cmds = @"
OPEN TeamX-CMS.txt
SHOW ALL SORT BY MARK DESC
EXIT
"@
Invoke-Test "SHOW ALL SORT BY MARK DESC (order)" $cmds { param($lines)
    $iCarol = IndexOfLine $lines "1003 | Carol Lee"
    $iAlice = IndexOfLine $lines "1001 | Alice Johnson"
    $iBob = IndexOfLine $lines "1002 | Bob Smith"
    return ($iCarol -ge 0) -and ($iAlice -ge 0) -and ($iBob -ge 0) -and ($iCarol -lt $iAlice) -and ($iAlice -lt $iBob)
}

# Test 3: INSERT duplicate ID
 $cmds = @"
OPEN TeamX-CMS.txt
INSERT
1001
Dummy Name
Dummy Prog
50
EXIT
"@
Invoke-Test "INSERT duplicate ID" $cmds { param($lines)
    return AssertContains $lines "Error: ID 1001 already exists."
}

# Test 4: INSERT new student 1010 and query it
 $cmds = @"
OPEN TeamX-CMS.txt
INSERT
1010
Test Student
Testing
88.00
QUERY 1010
SAVE
EXIT
"@
Invoke-Test "INSERT new student and QUERY" $cmds { param($lines)
    return AssertContains $lines "Inserted student 1010." -and (AssertContains $lines "Found: 1010 | Test Student | Testing | 88.00")
}

# Test 5: QUERY existing and non-existing
 $cmds = @"
OPEN TeamX-CMS.txt
QUERY 1002
QUERY 9999
EXIT
"@
Invoke-Test "QUERY existing and non-existing" $cmds { param($lines)
    return (AssertContains $lines "Found: 1002 | Bob Smith") -and (AssertContains $lines "Student with ID 9999 not found.")
}

# Test 6: UPDATE 1002 -> new name and mark
 $cmds = @"
OPEN TeamX-CMS.txt
UPDATE 1002
Robert Smith

79.50
QUERY 1002
SAVE
EXIT
"@
Invoke-Test "UPDATE existing student" $cmds { param($lines)
    return (AssertContains $lines "Updated student 1002.") -and (AssertContains $lines "Found: 1002 | Robert Smith | Information Systems | 79.50")
}

# Test 7: DELETE 1010 cancel then confirm
 $cmds = @"
OPEN TeamX-CMS.txt
DELETE 1010
no
DELETE 1010
yes
QUERY 1010
SAVE
EXIT
"@
Invoke-Test "DELETE with cancel then confirm" $cmds { param($lines)
    return (AssertContains $lines "Delete cancelled.") -and (AssertContains $lines "Deleted 1010.") -and (AssertContains $lines "Student with ID 1010 not found.")
}

# Test 8: Persistence check after save (re-open file and verify 1002 updated and 1010 gone)
 $cmds = @"
OPEN TeamX-CMS.txt
SHOW ALL
EXIT
"@
Invoke-Test "Persistence after SAVE" $cmds { param($lines)
    return (AssertContains $lines "1002 | Robert Smith") -and -not (AssertContains $lines "1010 | Test Student")
}

# Test 9: STATS (expect total 3 and average 85.00, highest 90, lowest 79.50)
 $cmds = @"
OPEN TeamX-CMS.txt
STATS
EXIT
"@
Invoke-Test "STATS values" $cmds { param($lines)
    return (AssertContains $lines "Total students: 3") -and (AssertContains $lines "Average mark: 85.00") -and (AssertContains $lines "Highest mark: 90.00") -and (AssertContains $lines "Lowest mark: 79.50")
}

# Test 10: SHOW TOP 2
 $cmds = @"
OPEN TeamX-CMS.txt
SHOW TOP 2
EXIT
"@
Invoke-Test "SHOW TOP 2" $cmds { param($lines)
    $iCarol = IndexOfLine $lines "Carol Lee"
    $iAlice = IndexOfLine $lines "Alice Johnson"
    return ($iCarol -ge 0) -and ($iAlice -ge 0) -and ($iCarol -lt $iAlice)
}

# Summary
Write-Host "`nTest summary:`n"
$passCount = ($results | Where-Object Passed).Count
$total = $results.Count
foreach ($r in $script:results) { Write-Host ("{0,-40} {1}" -f $r.Test, ($(if ($r.Passed) { 'PASS' } else { 'FAIL' }))) }
Write-Host "`nPassed $passCount / $total tests."
if ($passCount -ne $total) { Write-Host "Some tests failed." -ForegroundColor Yellow; exit 1 } else { Write-Host "All tests passed." -ForegroundColor Green; exit 0 }
