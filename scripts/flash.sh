#!/usr/bin/env bash
# Graba un ejemplo de PerifericosBasicos en la WeAct MSPM0G3507 con TI OpenOCD,
# usando el comando de PerifericosBasicos/HelloWorld/README.md ("Grabar").
set -euo pipefail

EXAMPLES_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/PerifericosBasicos"
PROBE="0x1a86:0x8012"   # WCH-LinkE en modo DAP
SPEED=1000              # kHz
DRY_RUN=0

# Colores ANSI solo si el flujo es una terminal (y NO_COLOR no está definido).
use_color() { [[ -t $1 && -z ${NO_COLOR:-} ]]; }
log() {
    local fd=$1 color=$2 tag=$3; shift 3
    if use_color "$fd"; then
        printf '\e[1;%sm[%s]\e[0m %s\n' "$color" "$tag" "$*" >&"$fd"
    else
        printf '[%s] %s\n' "$tag" "$*" >&"$fd"
    fi
}
info()  { log 1 34 INFO  "$@"; }
ok()    { log 1 32 OK    "$@"; }
warn()  { log 2 33 AVISO "$@"; }
die()   { log 2 31 ERROR "$@"; exit 1; }

# Ejemplos disponibles: "<Ejemplo> <ProyectoCCS>", uno por línea.
list_examples() {
    local proj dir
    for proj in "$EXAMPLES_DIR"/*/*/.project; do
        [[ -e $proj ]] || continue
        dir=$(dirname "$proj")
        echo "$(basename "$(dirname "$dir")") $(basename "$dir")"
    done
}

usage() {
    local b='' r=''
    use_color 1 && b=$'\e[1m' r=$'\e[0m'
    cat <<EOF
${b}Uso:${r} $(basename "$0") [opciones] <ejemplo>

Graba Debug/<Proyecto>.out del ejemplo con OpenOCD (compílalo antes en CCS, Ctrl+B).
<ejemplo> es la carpeta del ejemplo o el nombre del proyecto CCS (no distingue mayúsculas).

${b}Opciones:${r}
  -p, --probe VID:PID   Sonda CMSIS-DAP (por defecto: $PROBE, WCH-LinkE)
  -s, --speed KHZ       Velocidad del adaptador SWD (por defecto: $SPEED)
  -n, --dry-run         Muestra el comando de openocd sin ejecutarlo
  -h, --help            Muestra esta ayuda

${b}Ejemplos disponibles${r} (ejemplo → proyecto):
EOF
    list_examples | while read -r ex proj; do printf '  %-20s → %s\n' "$ex" "$proj"; done
    cat <<EOF

${b}Ejemplo:${r} $(basename "$0") HelloWorld
EOF
}

# --- Argumentos ---
target=''
while (($#)); do
    case $1 in
        -h|--help)    usage; exit 0 ;;
        -n|--dry-run) DRY_RUN=1 ;;
        -p|--probe)   (($# > 1)) || die "$1 requiere un valor VID:PID"; PROBE=$2; shift ;;
        -s|--speed)   (($# > 1)) || die "$1 requiere un valor en kHz";  SPEED=$2; shift ;;
        -*)           die "Opción desconocida: $1 (usa --help)" ;;
        *)            [[ -z $target ]] || die "Solo se admite un ejemplo (recibido '$target' y '$1')"; target=$1 ;;
    esac
    shift
done

[[ -n $target ]] || { usage >&2; die "Falta el ejemplo a grabar"; }
[[ $SPEED =~ ^[1-9][0-9]*$ ]] || die "Velocidad no válida: '$SPEED' (entero en kHz)"
[[ $PROBE =~ ^0x[0-9a-fA-F]{4}:0x[0-9a-fA-F]{4}$ ]] || die "Sonda no válida: '$PROBE' (formato 0x1a86:0x8012)"

# --- Resolver el ejemplo ---
example='' project=''
while read -r ex proj; do
    if [[ ${target,,} == "${ex,,}" || ${target,,} == "${proj,,}" ]]; then
        example=$ex project=$proj
        break
    fi
done < <(list_examples)
[[ -n $example ]] || die "No existe el ejemplo '$target'. Disponibles: $(list_examples | cut -d' ' -f1 | paste -sd' ')"

proj_dir="$EXAMPLES_DIR/$example/$project"
out="$proj_dir/Debug/$project.out"
[[ -f $out ]] || die "No se encontró $out. Compila el proyecto $project en CCS (Ctrl+B)."
for src in "$proj_dir"/main.c "$proj_dir"/*.syscfg; do
    [[ -e $src && $src -nt $out ]] && warn "$(basename "$src") es más reciente que $project.out: ¿falta recompilar?"
done

# --- Herramientas ---
openocd_bin=$(command -v openocd || true)
if [[ -z $openocd_bin ]]; then
    for candidate in "$HOME"/ti/ti-openocd_*/openocd/bin/openocd; do
        [[ -x $candidate ]] && openocd_bin=$candidate
    done
    [[ -n $openocd_bin ]] || die "No se encontró openocd. Instala TI OpenOCD y añade su bin/ al PATH."
    warn "openocd no está en el PATH; uso $openocd_bin"
fi
[[ -f "$(dirname "$openocd_bin")/../share/openocd/scripts/target/ti_mspm0.cfg" ]] ||
    die "$openocd_bin no incluye target/ti_mspm0.cfg. Usa TI OpenOCD, no el de la distribución."

# --- Grabar ---
cmd=("$openocd_bin"
     -f interface/cmsis-dap.cfg -c "cmsis-dap vid_pid ${PROBE/:/ }"
     -c "adapter speed $SPEED" -f target/ti_mspm0.cfg
     -c "program {$out} verify reset exit")

info "Ejemplo: $example (proyecto $project)"
info "Binario: $out"
info "Sonda:   $PROBE a $SPEED kHz"
if ((DRY_RUN)); then
    warn "Simulación (--dry-run): no se graba nada"
    echo "${cmd[*]@Q}"
    exit 0
fi

if "${cmd[@]}"; then
    ok "$project grabado y verificado"
else
    die "OpenOCD falló (código $?). Revisa la conexión SWD y que la sonda esté en modo DAP."
fi
