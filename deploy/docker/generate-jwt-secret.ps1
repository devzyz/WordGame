param(
    [int]$Bytes = 64
)

if ($Bytes -lt 32) {
    throw "Bytes must be at least 32."
}

$buffer = New-Object byte[] $Bytes
$rng = [System.Security.Cryptography.RandomNumberGenerator]::Create()
$rng.GetBytes($buffer)

[Convert]::ToBase64String($buffer).
    TrimEnd("=").
    Replace("+", "-").
    Replace("/", "_")
