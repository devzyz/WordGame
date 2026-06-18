param(
    [int]$Length = 32
)

if ($Length -lt 16) {
    throw "Length must be at least 16."
}

$upper = "ABCDEFGHJKLMNPQRSTUVWXYZ"
$lower = "abcdefghijkmnopqrstuvwxyz"
$digits = "23456789"
$symbols = "_-."
$all = "$upper$lower$digits$symbols"
$rng = [System.Security.Cryptography.RandomNumberGenerator]::Create()

function Get-SecureInt {
    param([int]$MaxExclusive)

    $bytes = New-Object byte[] 4
    $rng.GetBytes($bytes)
    return [int]([BitConverter]::ToUInt32($bytes, 0) % [uint32]$MaxExclusive)
}

function Get-RandomChar {
    param([string]$Chars)

    $index = Get-SecureInt $Chars.Length
    return $Chars[$index]
}

$chars = New-Object System.Collections.Generic.List[char]
$chars.Add((Get-RandomChar $upper))
$chars.Add((Get-RandomChar $lower))
$chars.Add((Get-RandomChar $digits))
$chars.Add((Get-RandomChar $symbols))

for ($i = $chars.Count; $i -lt $Length; $i++) {
    $chars.Add((Get-RandomChar $all))
}

for ($i = $chars.Count - 1; $i -gt 0; $i--) {
    $j = Get-SecureInt ($i + 1)
    $tmp = $chars[$i]
    $chars[$i] = $chars[$j]
    $chars[$j] = $tmp
}

-join $chars
