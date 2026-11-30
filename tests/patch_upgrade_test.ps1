param([Parameter(Mandatory=$true)][string]$Root,
      [Parameter(Mandatory=$true)][string]$Scratch)
$ErrorActionPreference = 'Stop'
$ast = [Management.Automation.Language.Parser]::ParseFile(
    (Join-Path $Root 'tools/preparar_dependencias.ps1'), [ref]$null, [ref]$null)
foreach ($name in @('Verificar-Comando', 'Probar-ParcheAplicado', 'Aplicar-Parche', 'Aplicar-ParchesMenu')) {
    $node = $ast.Find({ param($n)
        $n -is [Management.Automation.Language.FunctionDefinitionAst] -and $n.Name -eq $name
    }, $true)
    if (!$node) { throw "No se encontro $name" }
    . ([scriptblock]::Create($node.Extent.Text))
}
$fixtureRoot = Join-Path $Scratch ('patch-upgrade-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $fixtureRoot | Out-Null
foreach ($case in @(
    @('ui', 'recomp-ui', 'patches/recomp-ui', 'arcade-v1.0.patch', 'arcade-v1.0.1-editor.patch'),
    @('engine', 'deps/nesrecomp-arcade', 'patches/nesrecomp', 'arcade-v0.9.patch', 'arcade-v1.0.1-estable.patch'))) {
    $source = Join-Path $Root $case[1]
    $fixture = Join-Path $fixtureRoot $case[0]
    $archive = Join-Path $fixtureRoot ($case[0] + '.tar')
    New-Item -ItemType Directory -Path $fixture | Out-Null
    git -C $source archive --format=tar "--output=$archive" HEAD
    Verificar-Comando 'No se pudo crear la copia local de la revision fijada.'
    tar -xf $archive -C $fixture
    Verificar-Comando 'No se pudo extraer la copia de prueba.'
    git -C $fixture init --quiet
    Verificar-Comando 'No se pudo aislar la copia de prueba.'
    $patchRoot = Join-Path $Root $case[2]
    $current = Join-Path $patchRoot $case[4]
    $previous = @('arcade-v1.0.1-editor.patch', 'arcade-v1.0.1-colores.patch',
                  'arcade-v1.0.1.patch', $case[3]) |
        Where-Object { $_ -ne $case[4] } | ForEach-Object { Join-Path $patchRoot $_ }
    $sentinel = Join-Path $fixture 'mis-cambios-locales.txt'
    [IO.File]::WriteAllText($sentinel, 'conservar')

    Aplicar-Parche $fixture $current $case[0] $previous
    Aplicar-Parche $fixture $current $case[0] $previous
    git -C $fixture apply --reverse $current
    Verificar-Comando 'Fallo la aplicacion limpia o la idempotencia.'
    $menu = Join-Path $patchRoot 'arcade-v1.0.2-menu.patch'
    $ajustes = Join-Path $patchRoot 'arcade-v1.0.2-ajustes.patch'
    $grid = Join-Path $patchRoot 'arcade-v1.0.3-grid.patch'
    $diseno = Join-Path $patchRoot 'arcade-diseno-menus.patch'
    $filtros = Join-Path $patchRoot 'arcade-v1.0.5-filtros.patch'
    $android = Join-Path $patchRoot 'arcade-android.patch'
    $pantalla = Join-Path $patchRoot 'arcade-android-display.patch'
    $rendimiento = Join-Path $patchRoot 'arcade-android-performance.patch'
    $interfaz = Join-Path $patchRoot 'arcade-android-interface.patch'
    $capas = @{ android = $android; pantallaAndroid = $pantalla; rendimientoAndroid = $rendimiento; interfazAndroid = $interfaz }
    if ($case[0] -eq 'engine') {
        $cadencia = Join-Path $patchRoot 'arcade-android-pacing.patch'
        $capas.cadenciaAndroid = $cadencia
        $videoNativo = Join-Path $patchRoot 'arcade-android-native60.patch'
        $capas.videoNativoAndroid = $videoNativo
    }
    $bordes = Join-Path $patchRoot 'arcade-pc-outlines.patch'
    $capasPc = @($bordes)
    if ($case[0] -eq 'engine') {
        $fondoPc = Join-Path $patchRoot 'arcade-pc-background.patch'
        $mascaraPc = Join-Path $patchRoot 'arcade-pc-sprite-mask.patch'
        $capasPc = @($fondoPc, $mascaraPc, $bordes)
    }
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros @capas -capasPc $capasPc
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros @capas -capasPc $capasPc
    if ($case[0] -eq 'engine') {
        $rendimientoPc = Join-Path $patchRoot 'arcade-pc-performance.patch'
        $capasConRendimiento = $capasPc + $rendimientoPc
        Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros @capas -capasPc $capasConRendimiento
        Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros @capas -capasPc $capasConRendimiento
        git -C $fixture apply --reverse $rendimientoPc
        Verificar-Comando 'Fallo la actualizacion de rendimiento desde los bordes en PC.'
    }
    git -C $fixture apply --reverse $bordes
    Verificar-Comando 'Fallo la aplicacion o la idempotencia de bordes del juego.'
    if ($case[0] -eq 'engine') {
        git -C $fixture apply --reverse $mascaraPc
        Verificar-Comando 'No se pudo restablecer la mascara de sprites.'
        git -C $fixture apply --reverse $fondoPc
        Verificar-Comando 'No se pudo restablecer la cobertura de fondo.'
        Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros @capas
        Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros @capas
        git -C $fixture apply --reverse $videoNativo
        Verificar-Comando 'Fallo la aplicacion o la idempotencia del video nativo Android.'
        Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros @capas
        git -C $fixture apply --reverse $videoNativo
        Verificar-Comando 'No se pudo actualizar desde la quinta version Android.'
        $capas.Remove('videoNativoAndroid')
        Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros @capas
        Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros @capas
        git -C $fixture apply --reverse $cadencia
        Verificar-Comando 'Fallo la aplicacion o la idempotencia de la cadencia Android.'
        Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros @capas
        git -C $fixture apply --reverse $cadencia
        Verificar-Comando 'No se pudo actualizar desde la cuarta version Android.'
        $capas.Remove('cadenciaAndroid')
    }
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros @capas
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros @capas
    git -C $fixture apply --reverse $interfaz
    Verificar-Comando 'Fallo la aplicacion o la idempotencia de la interfaz Android.'
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros @capas
    git -C $fixture apply --reverse $interfaz
    Verificar-Comando 'No se pudo actualizar desde la tercera version Android.'
    $capas.Remove('interfazAndroid')
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros @capas
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros @capas
    git -C $fixture apply --reverse $rendimiento
    Verificar-Comando 'Fallo la aplicacion o la idempotencia del parche de rendimiento Android.'
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros @capas
    git -C $fixture apply --reverse $rendimiento
    Verificar-Comando 'No se pudo actualizar desde la segunda version Android.'
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros -android $android -pantallaAndroid $pantalla
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros -android $android -pantallaAndroid $pantalla
    git -C $fixture apply --reverse $pantalla
    Verificar-Comando 'Fallo la aplicacion limpia o la idempotencia del ajuste de pantalla Android.'
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros -android $android -pantallaAndroid $pantalla
    git -C $fixture apply --reverse $pantalla
    Verificar-Comando 'No se pudo actualizar desde la primera version Android.'
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros -android $android
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros -android $android
    git -C $fixture apply --reverse $android
    Verificar-Comando 'Fallo la aplicacion limpia o la idempotencia de Android.'
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros -android $android
    git -C $fixture apply --reverse $android
    Verificar-Comando 'No se pudo actualizar la compatibilidad desde v1.0.5.'
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros
    git -C $fixture apply --reverse $filtros
    Verificar-Comando 'Fallo la aplicacion limpia o la idempotencia de los filtros.'
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno -filtros $filtros
    git -C $fixture apply --reverse $filtros
    Verificar-Comando 'No se pudo actualizar los filtros desde v1.0.4.'
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno
    git -C $fixture apply --reverse $diseno
    Verificar-Comando 'Fallo la aplicacion limpia o la idempotencia del diseno de menus.'
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous -diseno $diseno
    git -C $fixture apply --reverse $diseno
    Verificar-Comando 'No se pudo actualizar el diseno desde v1.0.3.'
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous
    git -C $fixture apply --reverse $grid
    Verificar-Comando 'Fallo la aplicacion limpia o la idempotencia de Grid.'
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous
    git -C $fixture apply --reverse $grid
    Verificar-Comando 'No se pudo actualizar Grid desde v1.0.2.'
    git -C $fixture apply --reverse $ajustes
    Verificar-Comando 'Fallo la aplicacion limpia o la idempotencia de los ajustes.'
    git -C $fixture apply --reverse $menu
    Verificar-Comando 'Los ajustes alteraron la capa del menu publicado.'
    git -C $fixture apply --reverse $current
    Verificar-Comando 'El parche del menu altero la base de v1.0.1.'

    # Reproduce an existing developer checkout of the published menu.
    Aplicar-Parche $fixture $current $case[0]
    Aplicar-Parche $fixture $menu $case[0]
    Aplicar-ParchesMenu $fixture $current $menu $ajustes $grid $case[0] $previous
    git -C $fixture apply --reverse $grid
    Verificar-Comando 'No se pudo aplicar Grid sobre el menu publicado.'
    git -C $fixture apply --reverse $ajustes
    Verificar-Comando 'No se pudieron actualizar los ajustes sobre el menu publicado.'
    git -C $fixture apply --reverse $menu
    Verificar-Comando 'No se pudo restablecer el menu publicado.'
    git -C $fixture apply --reverse $current
    Verificar-Comando 'El parche del menu altero la base de v1.0.1.'
    foreach ($old in $previous) {
        git -C $fixture apply $old
        Verificar-Comando 'No se pudo preparar la version anterior.'
        Aplicar-Parche $fixture $current $case[0] $previous
        git -C $fixture apply --reverse --check $current
        Verificar-Comando 'La migracion no llego al parche actual.'
        git -C $fixture apply --reverse $current
        Verificar-Comando 'No se pudo restablecer la copia de prueba.'
    }
    if ([IO.File]::ReadAllText($sentinel) -ne 'conservar') { throw 'Se altero un archivo ajeno al parche.' }
    Write-Output ("PASS $($case[0]): limpio, idempotente y actualizacion desde el menu publicado y $($previous.Count) bases anteriores.")
}
