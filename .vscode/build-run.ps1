param(
    [Parameter(Mandatory = $true)]
    [string] $Source,

    [switch] $BuildOnly
)

$ErrorActionPreference = 'Stop'
$workspace = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$sourcePath = (Resolve-Path $Source).Path
$workspacePrefix = $workspace.TrimEnd('\') + '\'
if (-not $sourcePath.StartsWith($workspacePrefix, [System.StringComparison]::OrdinalIgnoreCase)) {
    throw "The active source must be inside the workspace: $sourcePath"
}
$relativeSource = $sourcePath.Substring($workspacePrefix.Length).Replace('\', '/')
$compiler = 'C:\msys64\ucrt64\bin\g++.exe'
if (-not (Test-Path -LiteralPath $compiler)) {
    throw "C++ compiler not found: $compiler"
}

$gameSources = @{
    'main.cpp' = @(
        'main.cpp',
        'Game #3_5x5 TicTacToe/TicTacToe5x5_Game.cpp',
        'Game #4_Word TicTacToe/Word_Tic_Tac_Toe_Game.cpp',
        'Game #5_Misere TicTacToe/Misere_TicTacToe.cpp',
        'Game #6_Diamond TicTacToe/Diamond_TicTacToe.cpp',
        'Game #7_Kamel/FourByFour_game.cpp',
        'Kamel #7-#8-#9/Game #8/Pyramid_Game.cpp',
        'Marcel #1-#2/#1/SUS_game.cpp',
        'Marcel #1-#2/#2/FourInARow_game.cpp',
        'Game #9/Numerical_Game.cpp'
    )
    'Game #4_Word TicTacToe/main.cpp' = @(
        'Game #4_Word TicTacToe/main.cpp',
        'Game #4_Word TicTacToe/Word_Tic_Tac_Toe_Game.cpp'
    )
    'Game #5_Misere TicTacToe/main.cpp' = @(
        'Game #5_Misere TicTacToe/main.cpp',
        'Game #5_Misere TicTacToe/Misere_TicTacToe.cpp'
    )
    'Game #6_Diamond TicTacToe/main.cpp' = @(
        'Game #6_Diamond TicTacToe/main.cpp',
        'Game #6_Diamond TicTacToe/Diamond_TicTacToe.cpp'
    )
    'Game #7_Kamel/main.cpp' = @(
        'Game #7_Kamel/main.cpp',
        'Game #7_Kamel/FourByFour_game.cpp'
    )
    'Kamel #7-#8-#9/Game #7/main.cpp' = @(
        'Kamel #7-#8-#9/Game #7/main.cpp',
        'Kamel #7-#8-#9/Game #7/FourByFour_game.cpp'
    )
    'Kamel #7-#8-#9/Game #8/main.cpp' = @(
        'Kamel #7-#8-#9/Game #8/main.cpp',
        'Kamel #7-#8-#9/Game #8/Pyramid_Game.cpp'
    )
    'Marcel #1-#2/#1/main.cpp' = @(
        'Marcel #1-#2/#1/main.cpp',
        'Marcel #1-#2/#1/SUS_game.cpp'
    )
    'Marcel #1-#2/#2/main.cpp' = @(
        'Marcel #1-#2/#2/main.cpp',
        'Marcel #1-#2/#2/FourInARow_game.cpp'
    )
}

if (-not $gameSources.ContainsKey($relativeSource)) {
    throw "No game build is configured for active source: $relativeSource"
}

$output = if ($BuildOnly) {
    Join-Path $PSScriptRoot 'current-game.exe'
} else {
    Join-Path ([System.IO.Path]::GetTempPath()) ([System.IO.Path]::GetRandomFileName() + '.exe')
}
$arguments = @('-std=c++17', "-I$workspace")
foreach ($gameSource in $gameSources[$relativeSource]) {
    $arguments += (Join-Path $workspace $gameSource)
}
$arguments += @('-o', $output)

try {
    Write-Host "Building $relativeSource..."
    & $compiler @arguments
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
    Write-Host 'Build succeeded.'

    if (-not $BuildOnly) {
        & $output
        exit $LASTEXITCODE
    }
}
finally {
    if (-not $BuildOnly -and (Test-Path -LiteralPath $output)) {
        Remove-Item -LiteralPath $output -Force
    }
}
