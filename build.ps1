param([Parameter(Mandatory=$true)][string]$DataRoot, [switch]$CompileOnly)
$ErrorActionPreference = "Stop"
$data = (Resolve-Path -LiteralPath $DataRoot).Path
$missing = Get-Content "$PSScriptRoot/private-inputs.txt" | Where-Object {
    !(Test-Path -LiteralPath (Join-Path $data $_) -PathType Leaf)
}
if ($missing) { throw "Missing R6 inputs: $($missing -join ', ')" }
$dk = if ($env:DEVKITPRO -and (Test-Path "$env:DEVKITPRO/libctru")) { $env:DEVKITPRO } else { "C:/devkitPro" }
$env:Path = "$dk/tools/bin;$dk/devkitARM/bin;$env:Path"
$build = New-Item -ItemType Directory -Path "$PSScriptRoot/build" -Force
Push-Location $build.FullName
try {
    picasso -o view.shbin ../source/view.v.pica
    if ($LASTEXITCODE) { throw "Shader assembly failed" }
    $bytes = [IO.File]::ReadAllBytes("$($build.FullName)/view.shbin")
    "static const unsigned char view_shbin[] __attribute__((aligned(4)))={" + ($bytes -join ',') + "}; static const unsigned view_shbin_size=sizeof(view_shbin);" | Set-Content view_shbin.h -Encoding ascii
    arm-none-eabi-gcc -O3 -DCOURSE_TEST -DCAMPAIGN -Wall -march=armv6k -mtune=mpcore -mfloat-abi=hard -mfpu=vfp -mtp=soft -D__3DS__ -I.. -I. "-I$data" "-I$dk/libctru/include" ../source/main.c "-specs=3dsx.specs" "-L$dk/libctru/lib" -lcitro3d -lctru -lm -o WorldNative.elf
    if ($LASTEXITCODE) { throw "Compile failed" }
    if ($CompileOnly) { return }
    smdhtool --create "3D World Native" "R6 - New Nintendo 3DS" "Kondo" "$data/icon.png" WorldNative.smdh
    if ($LASTEXITCODE) { throw "Icon packaging failed" }
    3dsxtool WorldNative.elf WorldNative.3dsx "--smdh=WorldNative.smdh" "--romfs=$data/romfstest"
    if ($LASTEXITCODE) { throw "Packaging failed" }
} finally {
    Pop-Location
}
