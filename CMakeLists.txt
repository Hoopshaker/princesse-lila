cmake_minimum_required(VERSION 3.16)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain file")
endif()

project(princesse C)
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

set(VITA_APP_NAME "Princesse Lila")
set(VITA_TITLEID  "PRLA00001")
set(VITA_VERSION  "03.00")

# -Os et non -O2 : avec -O2, vita-elf-create plante (« Cannot allocate ... bytes
# for SCE data at end of segment 0; segment 1 overlaps ») depuis l'ajout des
# langues ; le jeu n'utilise que 0,2 ms de processeur par image. Si l'erreur
# revient, changer d'option d'optimisation suffit en général.
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Os -Wall -Wno-misleading-indentation")

add_executable(princesse src/main.c)
target_link_libraries(princesse
  SDL2
  # Dépendances du SDL2 récent de VitaSDK (rendu vitaGL inutilisé, cf. main.c).
  # Stub faible : le jeu démarre sans libshacccg.suprx.
  vitaGL vitashark mathneon SceShaccCg_stub_weak SceShaccCgExt taihen_stub SceProcessmgr_stub stdc++
  m
  SceDisplay_stub SceCtrl_stub SceAudio_stub SceAudioIn_stub SceSysmodule_stub SceGxm_stub
  SceCommonDialog_stub SceAppUtil_stub SceTouch_stub SceHid_stub SceMotion_stub
  SceIme_stub SceAppMgr_stub ScePower_stub SceKernelDmacMgr_stub SceIofilemgr_stub pthread
)

vita_create_self(eboot.bin princesse UNSAFE)

file(GLOB_RECURSE VOIX RELATIVE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/voix/*.wav) # voix/fr, voix/en, voix/es, bruitages
set(VOIX_ARGS)
foreach(f ${VOIX})
  list(APPEND VOIX_ARGS FILE ${CMAKE_SOURCE_DIR}/${f} ${f})
endforeach()

file(GLOB IMAGES RELATIVE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/images/*.bmp) # produites par tools/gen_images.py
foreach(f ${IMAGES})
  list(APPEND VOIX_ARGS FILE ${CMAKE_SOURCE_DIR}/${f} ${f})
endforeach()

vita_create_vpk(princesse.vpk ${VITA_TITLEID} eboot.bin
  VERSION ${VITA_VERSION}
  NAME ${VITA_APP_NAME}
  FILE sce_sys/icon0.png sce_sys/icon0.png
  FILE sce_sys/livearea/contents/bg.png sce_sys/livearea/contents/bg.png
  FILE sce_sys/livearea/contents/startup.png sce_sys/livearea/contents/startup.png
  FILE sce_sys/livearea/contents/template.xml sce_sys/livearea/contents/template.xml
  ${VOIX_ARGS}
)
