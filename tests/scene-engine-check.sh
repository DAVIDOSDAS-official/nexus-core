#!/usr/bin/env bash
#
# The live wallpaper engine stays an engine (0.2.38):
#
#   1. no theme is named anywhere in it, so a second theme needs no code;
#   2. a theme folder holds data only: theme.json and pictures;
#   3. the shader comes from inside the program, never from a file name
#      a theme could set;
#   4. the image installs the engine, the wallpaper and the themes.
#
#     scene-engine-check.sh SOURCE_DIR
#     scene-engine-check.sh SOURCE_DIR --self-test   breaks a copy, four
#                                                    ways, and must notice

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
                theme.json|*.jpg|*.png) ;;
                *) echo "FAIL: ${file} is not theme data"; bad=1 ;;
            esac
        done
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
plant "the image leaves the engine out" "sed -i '/NEXUS_BUILD_SCENE=ON/d' image/Containerfile"
exit "${missed}"
