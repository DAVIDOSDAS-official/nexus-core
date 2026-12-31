#!/usr/bin/env bash
#
# The live wallpaper engine stays an engine (0.2.38):
#
#   1. no theme is named anywhere in it, so a second theme needs no code;
#   2. a theme folder holds data only: theme.json, pictures and the
#      text of its licence, which must be there;
#   3. the shader comes from inside the program, never from a file name
#      a theme could set;
#   4. the image installs the engine, the wallpaper and the themes;
#   5. the wallpaper starts on Balanced, and Ultra says that it uses more
#      power;
#   6. the mouse is read from the window, and clicks reach the desktop.
#
#     scene-engine-check.sh SOURCE_DIR
#     scene-engine-check.sh SOURCE_DIR --self-test   breaks a copy in
#                                                    several ways, and
#                                                    must notice

set -u
source_dir="$1"

check() {
    local root="$1" bad=0 theme id file
    local engine=("${root}/gui/scene" "${root}/system/src/scene_theme.cpp"
                  "${root}/system/include/nexus/system/scene_theme.hpp")
    for theme in "${root}"/image/themes/*/; do
        id="$(basename "${theme}")"
        # Comments may point to docs/SHOWCASE.md; nothing else may.
        if grep -rniw -- "${id}" "${engine[@]}" | grep -v 'docs/SHOWCASE.md'; then
            echo "FAIL: the engine names the theme ${id}"; bad=1
        fi
        for file in "${theme}"*; do
            case "$(basename "${file}")" in
                theme.json|LICENSE.txt|*.jpg|*.png) ;;
                *) echo "FAIL: ${file} is not theme data"; bad=1 ;;
            esac
        done
        [ -s "${theme}LICENSE.txt" ] || {
            echo "FAIL: the theme ${id} has no licence"; bad=1; }
    done
    if [ "$(grep -rh 'fragmentShader:\|vertexShader:' "${root}/gui/scene" --include=*.qml \
            | sort -u | tr -d ' ')" != 'fragmentShader:"qrc:/org/nexus/scene/scene.frag.qsb"' ]; then
        echo "FAIL: a shader that is not the built-in one"; bad=1
    fi
    for file in NEXUS_BUILD_SCENE=ON 'COPY gui/scene/wallpaper ' 'COPY image/themes ' \
                'COPY --from=builder /build/gui/scene/qml/org/nexus/scene '; do
        grep -qF -- "${file}" "${root}/image/Containerfile" || {
            echo "FAIL: the image build has no ${file}"; bad=1; }
    done
    file="${root}/gui/scene/wallpaper/contents"
    grep -A2 'name="Level"' "${file}/config/main.xml" | grep -q '<default>1</default>' || {
        echo "FAIL: the wallpaper does not start on Balanced"; bad=1; }
    if ! grep -A3 'cfg_Level === 3' "${file}/ui/config.qml" | grep -q 'more power'; then
        echo "FAIL: Ultra does not say that it uses more power"; bad=1
    fi
    # 0.2.45: the eye never moved in real Plasma; the icon layer takes the
    # hover. The mouse is read from the window, and never taken from it.
    if grep -q 'HoverHandler *{\|MouseArea *{' "${file}/ui/main.qml" ||
       ! grep -q 'Nexus.PointerWatch' "${file}/ui/main.qml"; then
        echo "FAIL: the wallpaper listens where the desktop's icons take the mouse"; bad=1
    fi
    if [ "$(sed -n '/::eventFilter/,/^}/p' "${root}/gui/scene/pointer_watch.cpp" \
            | grep -o 'return [^;]*' | sort -u)" != 'return false' ]; then
        echo "FAIL: the wallpaper may keep mouse events from the desktop"; bad=1
    fi
    grep -q 'i18n("Ultra (.*more power.*fan' "${file}/ui/config.qml" || {
        echo "FAIL: the list of levels does not say what Ultra costs"; bad=1; }
    return "${bad}"
}

if [ "${2:-}" != --self-test ]; then
    check "${source_dir}" && echo "PASS: the engine names no theme and takes no code from one"
    exit
fi

work="$(mktemp -d)"
trap 'rm -rf "${work}"' EXIT
missed=0
plant() {
    rm -rf "${work}/tree"
    mkdir -p "${work}/tree/system/src" "${work}/tree/system/include/nexus/system" \
             "${work}/tree/gui" "${work}/tree/image"
    cp "${source_dir}/system/src/scene_theme.cpp" "${work}/tree/system/src/"
    cp "${source_dir}/system/include/nexus/system/scene_theme.hpp" \
       "${work}/tree/system/include/nexus/system/"
    cp -r "${source_dir}/gui/scene" "${work}/tree/gui/"
    cp -r "${source_dir}/image/themes" "${source_dir}/image/Containerfile" "${work}/tree/image/"
    (cd "${work}/tree" && eval "$2")
    if check "${work}/tree" > /dev/null; then
        echo "MISSED: $1"; missed=1
    else
        echo "caught: $1"
    fi
}
first="$(basename "$(ls -d "${source_dir}"/image/themes/*/ | head -n 1)")"
plant "a theme named in the engine" "echo '// ${first}' >> gui/scene/theme_folder.cpp"
plant "a QML file in a theme" "touch image/themes/${first}/extra.qml"
plant "a shader from a theme" "sed -i 's|\"qrc:/org/nexus/scene/scene.frag.qsb\"|folder.shader|' gui/scene/SceneView.qml"
plant "a theme without its licence" "rm image/themes/${first}/LICENSE.txt"
plant "a start on Ultra" "sed -i 's|<default>1</default>|<default>3</default>|' gui/scene/wallpaper/contents/config/main.xml"
plant "Ultra without its warning" "sed -i 's/more power/more/g' gui/scene/wallpaper/contents/ui/config.qml"
plant "the image leaves the engine out" "sed -i '/NEXUS_BUILD_SCENE=ON/d' image/Containerfile"
plant "a HoverHandler for the mouse" "echo 'HoverHandler { }' >> gui/scene/wallpaper/contents/ui/main.qml"
plant "clicks kept from the desktop" "sed -i 's/return false;/return true;/' gui/scene/pointer_watch.cpp"
plant "Ultra's cost not in the list" "sed -i 's/Ultra (.*speed up)\"/Ultra\"/' gui/scene/wallpaper/contents/ui/config.qml"
exit "${missed}"
