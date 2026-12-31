#!/usr/bin/env bash
# Round 5: does /LTCG reorder the functions of one GL object?  Link renderer.cpp and
# string_ops.cpp alone, non-GL and GL, and print the MAP order of their own functions.
set -u
W=/workspace/th123/build/exp_r3/ltcgorder; mkdir -p $W; cd $W
T=/workspace/th123-dev
MSC=$T/msvc-in-container.sh
RUN=$T/run-wine-qemu.sh
LINK=$T/tools/msvc8-sp1/bin/link.exe
export WINEPREFIX=$T/wineprefix WINEARCH=win32
S=/workspace/th123/src
COMMON=(/nologo /c /O2 /MT /EHsc /Gy /DNDEBUG /D_WIN32_WINNT=0x0501 /fp:strict /fp:except- /I"Z:\\workspace\\th123\\src")
for src in graphics/renderer.cpp io/string_ops.cpp startup/audio_state.cpp; do
  base=$(basename $src .cpp)
  timeout -k 5 600 $RUN $MSC sp1 "${COMMON[@]}" "Z:\\workspace\\th123\\src\\${src//\//\\}" /Fo${base}_n.obj > cl.log 2>&1 < /dev/null; echo "cl $src exit $? $(grep -v '^$' cl.log | grep -iv 'renderer.cpp\|string_ops.cpp\|audio_state.cpp' | head -3)"
  timeout -k 5 600 $RUN $MSC sp1 "${COMMON[@]}" /GL "Z:\\workspace\\th123\\src\\${src//\//\\}" /Fo${base}_g.obj > cl.log 2>&1 < /dev/null; echo "cl $src /GL exit $?"
  for kind in n g; do
    ltcg=(); [ $kind = g ] && ltcg=(/LTCG)
    printf '%s\n' /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /OPT:NOREF /OPT:NOICF /DLL /NODEFAULTLIB /NOENTRY /FORCE:UNRESOLVED "${ltcg[@]}" \
      /MAP:${base}_$kind.map /OUT:${base}_$kind.exe ${base}_$kind.obj > ${base}_$kind.rsp
    timeout -k 5 600 $RUN wine $LINK @${base}_$kind.rsp > ${base}_$kind.log 2>&1 < /dev/null; echo "  link $base $kind exit $?"
    echo "  == $base $kind order:"
    grep -E "^ +0001:" ${base}_$kind.map | awk '{print $2}' | head -60 | paste -sd' ' | fold -w 220 | sed 's/^/     /'
  done
done
