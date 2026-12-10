
# Arcade Bros 1983 Recomp
# Prepara NESRecomp y recomp-ui sin sobrescribir cambios locales.

$ErrorActionPreference = 'Stop'

$proyecto = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
Set-Location $proyecto

$motor = Join-Path $proyecto 'deps\nesrecomp-arcade'
$ui = Join-Path $proyecto 'recomp-ui'

$revisionMotor = '5a2eddeecc646e9325bef53f3c711e119423f99c'
$revisionUI = '7c635c6b366a6e0d5d3c913a7fce6ec04dd9f256'

$parcheMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-v1.0.1-estable.patch'
$parcheUI = Join-Path $proyecto 'patches\recomp-ui\arcade-v1.0.1-editor.patch'
$menuMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-v1.0.2-menu.patch'
$menuUI = Join-Path $proyecto 'patches\recomp-ui\arcade-v1.0.2-menu.patch'
$ajustesMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-v1.0.2-ajustes.patch'
$ajustesUI = Join-Path $proyecto 'patches\recomp-ui\arcade-v1.0.2-ajustes.patch'
$gridMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-v1.0.3-grid.patch'
$gridUI = Join-Path $proyecto 'patches\recomp-ui\arcade-v1.0.3-grid.patch'
$disenoMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-diseno-menus.patch'
$disenoUI = Join-Path $proyecto 'patches\recomp-ui\arcade-diseno-menus.patch'
$filtrosMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-v1.0.5-filtros.patch'
$filtrosUI = Join-Path $proyecto 'patches\recomp-ui\arcade-v1.0.5-filtros.patch'
$androidMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-android.patch'
$androidUI = Join-Path $proyecto 'patches\recomp-ui\arcade-android.patch'
$pantallaAndroidMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-android-display.patch'
$pantallaAndroidUI = Join-Path $proyecto 'patches\recomp-ui\arcade-android-display.patch'
$rendimientoAndroidMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-android-performance.patch'
$rendimientoAndroidUI = Join-Path $proyecto 'patches\recomp-ui\arcade-android-performance.patch'
$interfazAndroidMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-android-interface.patch'
$interfazAndroidUI = Join-Path $proyecto 'patches\recomp-ui\arcade-android-interface.patch'
$cadenciaAndroidMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-android-pacing.patch'
$videoNativoAndroidMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-android-native60.patch'
$fondoPcMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-pc-background.patch'
$mascaraPcMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-pc-sprite-mask.patch'
$bordesPcMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-pc-outlines.patch'
$bordesPcUI = Join-Path $proyecto 'patches\recomp-ui\arcade-pc-outlines.patch'
$rendimientoPcMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-pc-performance.patch'
$sombrasPcMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-pc-shadows.patch'
$sombrasPcUI = Join-Path $proyecto 'patches\recomp-ui\arcade-pc-shadows.patch'
$marcosPcMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-pc-frames.patch'
$marcosPcUI = Join-Path $proyecto 'patches\recomp-ui\arcade-pc-frames.patch'
$nombresMarcosPcUI = Join-Path $proyecto 'patches\recomp-ui\arcade-pc-frame-labels.patch'
$capturasPcMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-pc-shadow-screenshots.patch'
$intensidadSombrasPcUI = Join-Path $proyecto 'patches\recomp-ui\arcade-pc-shadow-intensity.patch'
$idiomaMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-language.patch'
$efectosAndroidMotor = Join-Path $proyecto 'patches\nesrecomp\arcade-android-stage-effects.patch'
$idiomaUI = Join-Path $proyecto 'patches\recomp-ui\arcade-language.patch'
$efectosAndroidUI = Join-Path $proyecto 'patches\recomp-ui\arcade-android-stage-effects.patch'

$aspectoMotor = Join-Path $proyecto 'patches/nesrecomp/arcade-aspect.patch'
$aspectoUI = Join-Path $proyecto 'patches/recomp-ui/arcade-aspect.patch'
$selectorUI = Join-Path $proyecto 'patches/recomp-ui/arcade-rom-picker.patch'

function Verificar-Comando {
    param([string]$mensaje)

    if ($LASTEXITCODE -ne 0) {
        throw $mensaje
    }
}

function Probar-ParcheAplicado {
    param([string]$carpeta, [string]$parche)
    $ErrorActionPreference = 'SilentlyContinue'
    git -C $carpeta apply --reverse --check $parche 2>$null
    return $LASTEXITCODE -eq 0
}

function Aplicar-Parche {
    param(
        [string]$carpeta,
        [string]$parche,
        [string]$nombre,
        [string[]]$parchesAnteriores = @()
    )

    if (Probar-ParcheAplicado $carpeta $parche) {
        Write-Host "$nombre ya tiene el parche aplicado." -ForegroundColor Green
        return
    }

    # Reconocer las candidatas anteriores usadas en el otro PC.
    foreach ($parcheAnterior in $parchesAnteriores) {
        if (Probar-ParcheAplicado $carpeta $parcheAnterior) {
            git -C $carpeta apply --reverse $parcheAnterior
            Verificar-Comando "No se pudo retirar el parche anterior de $nombre."
            try {
                Aplicar-Parche $carpeta $parche $nombre
            } catch {
                git -C $carpeta apply $parcheAnterior
                Verificar-Comando "No se pudo restaurar el parche anterior de $nombre. Revisa la copia local."
                throw
            }
            return
        }
    }
    # Comprobar si puede aplicarse sin conflictos.
    git -C $carpeta apply --check $parche
    Verificar-Comando "El parche de $nombre no se puede aplicar."

    git -C $carpeta apply $parche
    Verificar-Comando "Error al aplicar el parche de $nombre."

    Write-Host "Parche de $nombre aplicado." -ForegroundColor Green
}

function Aplicar-ParchesMenu {
    param(
        [string]$carpeta,
        [string]$base,
        [string]$menu,
        [string]$ajustes,
        [string]$grid,
        [string]$nombre,
        [string[]]$basesAnteriores = @(),
        [string]$diseno,
        [string]$filtros,
        [string]$android,
        [string]$pantallaAndroid,
        [string]$rendimientoAndroid,
        [string]$interfazAndroid,
        [string]$cadenciaAndroid,
        [string]$videoNativoAndroid,
        [string[]]$capasPc = @()
    )

    # Las capas nuevas pueden cambiar el contexto de una capa anterior.
    # Comprobar primero la mas reciente evita intentar reaplicar la base.
    $capas = @((@($android, $pantallaAndroid, $rendimientoAndroid, $interfazAndroid, $cadenciaAndroid, $videoNativoAndroid) + $capasPc) |
        Where-Object { $_ })
    for ($i = $capas.Count - 1; $i -ge 0; --$i) {
        if (Probar-ParcheAplicado $carpeta $capas[$i]) {
            Write-Host "Las capas de $nombre ya estan aplicadas o listas para actualizar." -ForegroundColor Green
            for ($j = $i + 1; $j -lt $capas.Count; ++$j) {
                Aplicar-Parche $carpeta $capas[$j] (Split-Path $capas[$j] -Leaf)
            }
            return
        }
    }
    if ($filtros -and (Probar-ParcheAplicado $carpeta $filtros)) {
        Write-Host "Los filtros de $nombre ya estan aplicados." -ForegroundColor Green
    } else {
        if (!$diseno -or !(Probar-ParcheAplicado $carpeta $diseno)) {
            if (!(Probar-ParcheAplicado $carpeta $grid)) {
                if (!(Probar-ParcheAplicado $carpeta $ajustes)) {
                    if (!(Probar-ParcheAplicado $carpeta $menu)) {
                        Aplicar-Parche $carpeta $base $nombre $basesAnteriores
                        Aplicar-Parche $carpeta $menu "Menu nativo $nombre"
                    }
                    Aplicar-Parche $carpeta $ajustes "Ajustes del menu $nombre"
                }
                Aplicar-Parche $carpeta $grid "Grid $nombre"
            }
            if ($diseno) { Aplicar-Parche $carpeta $diseno "Diseno de menus $nombre" }
        }
        if ($filtros) { Aplicar-Parche $carpeta $filtros "Filtros visuales $nombre" }
    }
    foreach ($capa in $capas) { Aplicar-Parche $carpeta $capa (Split-Path $capa -Leaf) }
}

Write-Host "`n=== PREPARANDO DEPENDENCIAS ===" -ForegroundColor Cyan

# 1. Comprobar los parches
foreach ($parche in @($parcheMotor, $parcheUI, $menuMotor, $menuUI, $ajustesMotor, $ajustesUI,
                     $gridMotor, $gridUI, $disenoMotor, $disenoUI, $filtrosMotor, $filtrosUI,
                     $androidMotor, $androidUI, $pantallaAndroidMotor, $pantallaAndroidUI,
                     $rendimientoAndroidMotor, $rendimientoAndroidUI, $interfazAndroidMotor, $interfazAndroidUI,
                     $cadenciaAndroidMotor, $videoNativoAndroidMotor, $fondoPcMotor, $mascaraPcMotor,
                     $bordesPcMotor, $bordesPcUI, $rendimientoPcMotor, $sombrasPcMotor, $sombrasPcUI,
                     $marcosPcMotor, $marcosPcUI, $nombresMarcosPcUI, $capturasPcMotor, $intensidadSombrasPcUI,
                     $idiomaMotor, $idiomaUI, $efectosAndroidMotor, $efectosAndroidUI, $aspectoMotor, $aspectoUI, $selectorUI)) {
    if (!(Test-Path $parche -PathType Leaf)) {
        throw "No se encontro el parche: $parche"
    }
}

# 2. Preparar NESRecomp
if (!(Test-Path $motor)) {
    Write-Host "`nDescargando NESRecomp..." -ForegroundColor Cyan

    New-Item -ItemType Directory -Force `
        (Join-Path $proyecto 'deps') | Out-Null

    git clone --recurse-submodules `
        'https://github.com/mstan/nesrecomp.git' $motor

    Verificar-Comando 'No se pudo descargar NESRecomp.'

    git -C $motor checkout --detach $revisionMotor
    Verificar-Comando 'No se pudo seleccionar la revision de NESRecomp.'

    git -C $motor submodule update --init --recursive
    Verificar-Comando 'No se pudieron preparar los submodulos de NESRecomp.'
} else {
    Write-Host "`nNESRecomp ya existe. No se sobrescribira." -ForegroundColor Yellow
}

if (!(Test-Path (Join-Path $motor '.git'))) {
    throw 'La carpeta de NESRecomp no es un repositorio Git valido.'
}

$actualMotor = (git -C $motor rev-parse HEAD).Trim()
Verificar-Comando 'No se pudo verificar la revision de NESRecomp.'

if ($actualMotor -ne $revisionMotor) {
    throw 'NESRecomp tiene una revision diferente. No se modificara automaticamente.'
}

Aplicar-ParchesMenu $motor $parcheMotor $menuMotor $ajustesMotor $gridMotor 'NESRecomp' @(
    (Join-Path $proyecto 'patches\nesrecomp\arcade-v1.0.1-editor.patch'),
    (Join-Path $proyecto 'patches\nesrecomp\arcade-v1.0.1-colores.patch'),
    (Join-Path $proyecto 'patches\nesrecomp\arcade-v1.0.1.patch'),
    (Join-Path $proyecto 'patches\nesrecomp\arcade-v0.9.patch')) -diseno $disenoMotor -filtros $filtrosMotor `
    -android $androidMotor -pantallaAndroid $pantallaAndroidMotor -rendimientoAndroid $rendimientoAndroidMotor `
    -interfazAndroid $interfazAndroidMotor -cadenciaAndroid $cadenciaAndroidMotor -videoNativoAndroid $videoNativoAndroidMotor `
    -capasPc @($fondoPcMotor, $mascaraPcMotor, $bordesPcMotor, $rendimientoPcMotor, $sombrasPcMotor, $marcosPcMotor, $capturasPcMotor, $idiomaMotor, $efectosAndroidMotor, $aspectoMotor)

# 3. Preparar recomp-ui
if (!(Test-Path (Join-Path $ui '.git'))) {
    Write-Host "`nInicializando recomp-ui..." -ForegroundColor Cyan

    git -C $proyecto submodule update --init --recursive -- recomp-ui
    Verificar-Comando 'No se pudo inicializar recomp-ui.'
} else {
    Write-Host "`nrecomp-ui ya existe. No se sobrescribira." -ForegroundColor Yellow
}

if (!(Test-Path (Join-Path $ui '.git'))) {
    throw 'La carpeta recomp-ui no es un submodulo Git valido.'
}

$actualUI = (git -C $ui rev-parse HEAD).Trim()
Verificar-Comando 'No se pudo verificar la revision de recomp-ui.'

if ($actualUI -ne $revisionUI) {
    throw 'recomp-ui tiene una revision diferente. No se modificara automaticamente.'
}

Aplicar-ParchesMenu $ui $parcheUI $menuUI $ajustesUI $gridUI 'recomp-ui' @(
    (Join-Path $proyecto 'patches\recomp-ui\arcade-v1.0.1-colores.patch'),
    (Join-Path $proyecto 'patches\recomp-ui\arcade-v1.0.1.patch'),
    (Join-Path $proyecto 'patches\recomp-ui\arcade-v1.0.patch')) -diseno $disenoUI -filtros $filtrosUI `
    -android $androidUI -pantallaAndroid $pantallaAndroidUI -rendimientoAndroid $rendimientoAndroidUI `
    -interfazAndroid $interfazAndroidUI -capasPc @($bordesPcUI, $sombrasPcUI, $marcosPcUI, $nombresMarcosPcUI, $intensidadSombrasPcUI, $idiomaUI, $efectosAndroidUI, $aspectoUI, $selectorUI)

# 4. Compilar el recompilador de NES
$carpetaBuild = Join-Path $motor 'build\recompiler'
$exeRecompiler = Join-Path $carpetaBuild 'Release\NESRecomp.exe'

if (!(Test-Path $exeRecompiler)) {
    Write-Host "`nCompilando NESRecomp..." -ForegroundColor Cyan

    cmake -S (Join-Path $motor 'recompiler') `
        -B $carpetaBuild `
        -G 'Visual Studio 17 2022' -A x64

    Verificar-Comando 'Fallo la configuracion del recompilador.'

    cmake --build $carpetaBuild --config Release --parallel 4
    Verificar-Comando 'Fallo la compilacion del recompilador.'
} else {
    Write-Host "`nEl recompilador ya esta compilado." -ForegroundColor Green
}

Write-Host "`n=== DEPENDENCIAS PREPARADAS ===" -ForegroundColor Green
Write-Host 'NESRecomp: revision correcta y parche aplicado.'
Write-Host 'recomp-ui: revision correcta y traduccion aplicada.'
Write-Host 'Recompilador: disponible.'
Write-Host ''
Write-Host 'Ya puedes compilar Arcade Bros 1983 Recomp.'
