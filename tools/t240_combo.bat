@echo off
setlocal EnableExtensions
rem ---------------------------------------------------------------
rem  t240_combo.bat - crea t240.ini con la combinacion de botones
rem  que quieras para activar/desactivar t240.xex.
rem
rem  Uso:  t240_combo.bat                 (menu interactivo)
rem        t240_combo.bat START+BACK      (directo)
rem
rem  Despues copia el t240.ini que se crea en esta carpeta a
rem  Hdd1:\t240.ini en la consola y reinicia.
rem ---------------------------------------------------------------
set "OUT=%~dp0t240.ini"

if not "%~1"=="" (
    set "COMBO=%~1"
    goto :check
)

:menu
echo.
echo ============================================
echo  t240.xex  -  combinacion de botones
echo ============================================
echo   1) LT+RT+L3+R3   (la de siempre)
echo   2) START+BACK
echo   3) LB+RB
echo   4) A+B+X+Y
echo   5) Otra (escribirla a mano)
echo   0) Salir
echo.
set "OPT="
set /p "OPT=Opcion: "
if "%OPT%"=="0" goto :eof
if "%OPT%"=="1" set "COMBO=LT+RT+L3+R3"
if "%OPT%"=="1" goto :check
if "%OPT%"=="2" set "COMBO=START+BACK"
if "%OPT%"=="2" goto :check
if "%OPT%"=="3" set "COMBO=LB+RB"
if "%OPT%"=="3" goto :check
if "%OPT%"=="4" set "COMBO=A+B+X+Y"
if "%OPT%"=="4" goto :check
if "%OPT%"=="5" goto :custom
echo.
echo Opcion no valida.
goto :menu

:custom
echo.
echo Botones: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT
set "COMBO="
set /p "COMBO=Combinacion (separada con +): "
if "%COMBO%"=="" goto :menu

:check
rem quitar espacios
set "COMBO=%COMBO: =%"
if "%COMBO%"=="" goto :menu

rem validar cada boton de la combinacion
set "VALID= A B X Y LB RB LT RT BACK SELECT START L3 R3 UP DOWN LEFT RIGHT DU DD DL DR "
for %%A in (%COMBO:+= %) do (
    if not "%%A"=="" (
        echo %VALID% | findstr /I /C:" %%A " >nul
        if errorlevel 1 (
            echo.
            echo Boton no valido: %%A
            echo Validos: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT
            pause
            goto :menu
        )
    )
)

rem escribir el fichero
> "%OUT%" echo ; t240.ini - combinacion de botones de t240.xex
>> "%OUT%" echo ; Copia este fichero a Hdd1:\t240.ini en la consola y reinicia.
>> "%OUT%" echo combo=%COMBO%
echo.
echo Hecho: %OUT%
echo   combo=%COMBO%
echo Copia ese t240.ini a Hdd1:\t240.ini y reinicia la consola.
echo.
pause
exit /b 0
