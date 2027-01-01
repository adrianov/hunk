# Copyright © 2026 Peter Adrianov
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.22)
project(hunk VERSION 0.9.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.9 REQUIRED COMPONENTS Core Concurrent Widgets Svg WebEngineWidgets)

include(ExternalProject)
set(HUNK_MANDOC ${CMAKE_BINARY_DIR}/mandoc-bin/mandoc)
ExternalProject_Add(hunk_mandoc
  URL https://mandoc.bsd.lv/snapshots/mandoc-1.14.6.tar.gz
  URL_HASH SHA256=8bf0d570f01e70a6e124884088870cbed7537f36328d512909eb10cd53179d9c
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  PREFIX ${CMAKE_BINARY_DIR}/mandoc-build
  PATCH_COMMAND ${CMAKE_COMMAND} -DSRC=<SOURCE_DIR> -DPATCH=${CMAKE_SOURCE_DIR}/cmake/mandoc-pos.patch -P ${CMAKE_SOURCE_DIR}/cmake/apply-mandoc.cmake
  CONFIGURE_COMMAND ./configure
  BUILD_COMMAND $(MAKE) -j20 mandoc
  BUILD_IN_SOURCE TRUE
  INSTALL_COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/mandoc-bin
          COMMAND ${CMAKE_COMMAND} -E copy_if_different mandoc ${HUNK_MANDOC}
  BUILD_BYPRODUCTS ${HUNK_MANDOC}
)
set(HUNK_MAGIC_PREFIX ${CMAKE_BINARY_DIR}/libmagic)
set(HUNK_MAGIC_INCLUDE ${HUNK_MAGIC_PREFIX}/include)
set(HUNK_MAGIC_LIB ${HUNK_MAGIC_PREFIX}/lib/libmagic.a)
set(HUNK_MAGIC_MGC ${HUNK_MAGIC_PREFIX}/share/misc/magic.mgc)
ExternalProject_Add(hunk_libmagic
  URL https://www.astron.com/pub/file/file-5.48.tar.gz
  URL_HASH SHA256=ed14656883b23a364b4057c05595d93252da9bc473d30106519519d0da141283
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  PREFIX ${CMAKE_BINARY_DIR}/libmagic-build
  INSTALL_DIR ${HUNK_MAGIC_PREFIX}
  CONFIGURE_COMMAND <SOURCE_DIR>/configure --disable-shared --enable-static --disable-dependency-tracking --prefix=<INSTALL_DIR>
  BUILD_COMMAND $(MAKE) -j20
  INSTALL_COMMAND $(MAKE) install
  BUILD_BYPRODUCTS ${HUNK_MAGIC_LIB} ${HUNK_MAGIC_INCLUDE}/magic.h ${HUNK_MAGIC_MGC}
)
file(MAKE_DIRECTORY ${HUNK_MAGIC_INCLUDE})
add_library(hunk_magic STATIC IMPORTED GLOBAL)
set_target_properties(hunk_magic PROPERTIES
  IMPORTED_LOCATION ${HUNK_MAGIC_LIB}
  INTERFACE_INCLUDE_DIRECTORIES ${HUNK_MAGIC_INCLUDE}
)
add_dependencies(hunk_magic hunk_libmagic)
find_package(ZLIB REQUIRED)
find_library(HUNK_BZ2 bz2)
find_library(HUNK_LZMA lzma)
find_library(HUNK_ZSTD zstd)
set(HUNK_MAGIC_LINK hunk_magic ZLIB::ZLIB)
if(HUNK_BZ2)
  list(APPEND HUNK_MAGIC_LINK ${HUNK_BZ2})
endif()
if(HUNK_LZMA)
  list(APPEND HUNK_MAGIC_LINK ${HUNK_LZMA})
endif()
if(HUNK_ZSTD)
  list(APPEND HUNK_MAGIC_LINK ${HUNK_ZSTD})
endif()

include(FetchContent)
set(QLEMENTINE_SANDBOX OFF CACHE BOOL "" FORCE)
set(QLEMENTINE_SHOWCASE OFF CACHE BOOL "" FORCE)
FetchContent_Declare(Qlementine
  GIT_REPOSITORY https://github.com/oclero/qlementine.git
  GIT_TAG v1.5.2
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(Qlementine)

set(CMARK_TESTS OFF CACHE BOOL "" FORCE)
set(CMARK_SHARED OFF CACHE BOOL "" FORCE)
set(CMARK_STATIC ON CACHE BOOL "" FORCE)
set(CMAKE_AUTOMOC OFF)
FetchContent_Declare(cmark_gfm
  GIT_REPOSITORY https://github.com/github/cmark-gfm.git
  GIT_TAG 0.29.0.gfm.13
  GIT_SHALLOW TRUE
  PATCH_COMMAND sed -i.bak "/ext_scanners\\.re/d" extensions/CMakeLists.txt
  COMMAND sed -i.bak "/cmake_minimum_required(VERSION 3\\.[0-9][^0-9]/s/VERSION 3\\.[0-9]/VERSION 3.10/" CMakeLists.txt
)
FetchContent_MakeAvailable(cmark_gfm)

set(BUILD_SHARED_LIBS_WAS ${BUILD_SHARED_LIBS})
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(WEBP_BUILD_ANIM_UTILS OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_CWEBP OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_DWEBP OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_GIF2WEBP OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_IMG2WEBP OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_VWEBP OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_WEBPINFO OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_LIBWEBPMUX OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_WEBPMUX OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(hunk_webp
  URL https://storage.googleapis.com/downloads.webmproject.org/releases/webp/libwebp-1.6.0.tar.gz
  URL_HASH SHA256=e4ab7009bf0629fd11982d4c2aa83964cf244cffba7347ecd39019a9e38c4564
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(hunk_webp)

find_program(HUNK_MESON meson REQUIRED)
find_program(HUNK_NINJA ninja REQUIRED)
set(AVIF_CODEC_AOM OFF CACHE STRING "" FORCE)
set(AVIF_CODEC_DAV1D LOCAL CACHE STRING "" FORCE)
set(AVIF_BUILD_APPS OFF CACHE BOOL "" FORCE)
set(AVIF_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(AVIF_LIBYUV OFF CACHE STRING "" FORCE)
# Populate without adding, so LocalDav1d.cmake can be patched before add_subdirectory.
if(POLICY CMP0169)
  cmake_policy(SET CMP0169 OLD)
endif()
FetchContent_Declare(hunk_avif
  URL https://github.com/AOMediaCodec/libavif/archive/refs/tags/v1.4.2.tar.gz
  URL_HASH SHA256=2b645287340ba5a631d268b551dc2d72bd73ac33335962dd36dcdb6d8366921d
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_GetProperties(hunk_avif)
if(NOT hunk_avif_POPULATED)
  FetchContent_Populate(hunk_avif)
endif()
file(READ ${hunk_avif_SOURCE_DIR}/cmake/Modules/LocalDav1d.cmake HUNK_DAV1D_CMAKE)
if(NOT HUNK_DAV1D_CMAKE MATCHES "-C <BINARY_DIR> -j 8")
  string(REPLACE "-C <BINARY_DIR>" "-C <BINARY_DIR> -j 8" HUNK_DAV1D_CMAKE "${HUNK_DAV1D_CMAKE}")
endif()
string(REPLACE "-Denable_asm=true" "-Denable_asm=false" HUNK_DAV1D_CMAKE "${HUNK_DAV1D_CMAKE}")
file(WRITE ${hunk_avif_SOURCE_DIR}/cmake/Modules/LocalDav1d.cmake "${HUNK_DAV1D_CMAKE}")
add_subdirectory(${hunk_avif_SOURCE_DIR} ${hunk_avif_BINARY_DIR})
set(BUILD_SHARED_LIBS ${BUILD_SHARED_LIBS_WAS} CACHE BOOL "" FORCE)
set(CMAKE_AUTOMOC ON)

add_library(hunk_core STATIC
  src/diff/DiffDoc.cpp
  src/diff/DiffLoad.cpp
  src/diff/DiffLife.cpp
  src/diff/DiffText.cpp
  src/diff/DiffParse.cpp
  src/diff/DiffGit.cpp
  src/diff/DiffGap.cpp
  src/diff/DiffPath.cpp
  src/diff/Dedent.cpp
  src/diff/DefColor.cpp
  src/diff/NoteText.cpp
  src/diff/WordDiff.cpp
  src/diff/WordScan.cpp
  src/diff/WordAlign.cpp
  src/diff/DiffRevert.cpp
  src/diff/DiffZip.cpp
  src/diff/DiffLoose.cpp
  src/diff/DiffFold.cpp
  src/diff/DiffBlock.cpp
  src/diff/DiffSection.cpp
  src/diff/DiffHead.cpp
  src/syntax/SyntaxLang.cpp
  src/syntax/SyntaxScan.cpp
  src/syntax/SyntaxText.cpp
  src/syntax/SyntaxRegex.cpp
  src/syntax/SyntaxInterp.cpp
  src/syntax/SyntaxHere.cpp
  src/syntax/SyntaxWord.cpp
  src/syntax/SyntaxMd.cpp
  src/syntax/SyntaxEnv.cpp
  src/syntax/SyntaxCmake.cpp
  src/syntax/SyntaxToml.cpp
  src/syntax/SyntaxJson.cpp
  src/syntax/SyntaxScm.cpp
  src/syntax/SyntaxPbx.cpp
  src/syntax/SyntaxMan.cpp
  src/syntax/SyntaxDesktop.cpp
  src/syntax/SyntaxLock.cpp
  src/syntax/SyntaxIgnore.cpp
  src/syntax/SyntaxOwners.cpp
  src/syntax/SyntaxEnvFile.cpp
  src/syntax/SyntaxShell.cpp
  src/syntax/SyntaxIdent.cpp
  src/syntax/SyntaxEmph.cpp
  src/syntax/SyntaxErb.cpp
  src/syntax/SyntaxAttr.cpp
  src/syntax/SyntaxEmbed.cpp
  src/syntax/SyntaxEntity.cpp
  src/syntax/SyntaxHtml.cpp
  src/syntax/SyntaxSlim.cpp
  src/syntax/SyntaxSide.cpp
  src/diff/DiffPartial.cpp
  src/diff/DiffCassette.cpp
  src/lang/LangDef.cpp
  src/lang/LangTune.cpp
  src/lang/LangIndex.cpp
  src/lang/LangLex.cpp
  src/lang/LangNote.cpp
  src/lang/LangPick.cpp
  src/lang/LangUse.cpp
  src/lang/LangAsync.cpp
  src/lang/LangOld.cpp
  src/lang/LangWalk.cpp
  src/lang/LangHere.cpp
  src/lang/LangHint.cpp
  src/lang/LangGrep.cpp
  src/lang/LangRev.cpp
  src/lang/EnvTune.cpp
  src/lang/I18nYaml.cpp
  src/lang/I18nScalar.cpp
  src/lang/I18nKey.cpp
  src/lang/I18nLocale.cpp
  src/cpp/CppWord.cpp
  src/cpp/CppFunc.cpp
  src/cpp/CppVar.cpp
  src/cpp/CppType.cpp
  src/cpp/CppId.cpp
  src/cpp/CppStep.cpp
  src/cpp/CppWalk.cpp
  src/cpp/CppBind.cpp
  src/cpp/CppRange.cpp
  src/cpp/CppSpot.cpp
  src/cpp/CppUse.cpp
  src/cpp/CppInc.cpp
  src/cpp/CppHead.cpp
  src/cpp/CppTune.cpp
  src/rust/RustWord.cpp
  src/rust/RustRaw.cpp
  src/rust/RustScan.cpp
  src/rust/RustItem.cpp
  src/rust/RustImpl.cpp
  src/rust/RustStep.cpp
  src/rust/RustWalk.cpp
  src/swift/SwiftName.cpp
  src/swift/SwiftUse.cpp
  src/swift/SwiftWalk.cpp
  src/rust/RustParam.cpp
  src/rust/RustBind.cpp
  src/rust/RustName.cpp
  src/rust/RustSpot.cpp
  src/rust/RustMod.cpp
  src/rust/RustUse.cpp
  src/rust/RustTune.cpp
  src/swift/SwiftTune.cpp
  src/py/PyDoc.cpp
  src/py/PyName.cpp
  src/py/PyScan.cpp
  src/py/PyTune.cpp
  src/py/PyUse.cpp
  src/py/PyWalk.cpp
  src/go/GoName.cpp
  src/go/GoStep.cpp
  src/go/GoTune.cpp
  src/go/GoWalk.cpp
  src/go/GoWord.cpp
  src/js/JsWord.cpp
  src/js/JsName.cpp
  src/js/JsShort.cpp
  src/js/JsStep.cpp
  src/js/JsWalk.cpp
  src/js/JsTune.cpp
  src/ruby/RubyDef.cpp
  src/ruby/RubyScan.cpp
  src/ruby/RubySig.cpp
  src/ruby/RubyCase.cpp
  src/ruby/RubyConst.cpp
  src/ruby/RubyParent.cpp
  src/ruby/RubySchema.cpp
  src/ruby/RubyColumn.cpp
  src/ruby/RubyTable.cpp
  src/ruby/RubySuper.cpp
  src/ruby/RubyMix.cpp
  src/ruby/RubyHost.cpp
  src/ruby/RubyCiteMix.cpp
  src/ruby/RubyScope.cpp
  src/ruby/RubyFrame.cpp
  src/ruby/RubyNest.cpp
  src/ruby/RubyLocal.cpp
  src/ruby/RubyReader.cpp
  src/ruby/RubyAttr.cpp
  src/ruby/RubyAssign.cpp
  src/ruby/RubyParam.cpp
  src/ruby/RubyDsl.cpp
  src/ruby/RubyDefine.cpp
  src/ruby/RubyEach.cpp
  src/ruby/RubyLoose.cpp
  src/ruby/RubyEnum.cpp
  src/ruby/RubyHash.cpp
  src/ruby/RubyHashKeys.cpp
  src/ruby/RubyHashRead.cpp
  src/ruby/RubyHashUse.cpp
  src/ruby/RubyEnumHost.cpp
  src/ruby/RubyArg.cpp
  src/ruby/RubyGroup.cpp
  src/ruby/RubyParams.cpp
  src/ruby/RubyLet.cpp
  src/ruby/RubyDescribe.cpp
  src/ruby/RubyGrape.cpp
  src/ruby/RubyHelpers.cpp
  src/ruby/RubyChain.cpp
  src/ruby/RubyLead.cpp
  src/ruby/RubyDetail.cpp
  src/ruby/RubyFileLines.cpp
  src/ruby/RubyLines.cpp
  src/ruby/RubyType.cpp
  src/ruby/RubyProc.cpp
  src/ruby/RubyReturn.cpp
  src/ruby/RubyQuote.cpp
  src/ruby/RubyAction.cpp
  src/ruby/RubyActDef.cpp
  src/ruby/RubyFollow.cpp
  src/ruby/RubyForward.cpp
  src/ruby/RubyOwner.cpp
  src/ruby/RubyFactory.cpp
  src/ruby/RubyReceiver.cpp
  src/ruby/RubyNew.cpp
  src/ruby/RubyParen.cpp
  src/ruby/RubyCall.cpp
  src/ruby/RubyBuilt.cpp
  src/ruby/RubyBody.cpp
  src/ruby/RubyUse.cpp
  src/ruby/RubyCite.cpp
  src/ruby/RubyTune.cpp
  src/review/ReviewExport.cpp
)
target_include_directories(hunk_core PUBLIC
  ${CMAKE_SOURCE_DIR}/src/app
  ${CMAKE_SOURCE_DIR}/src/window
  ${CMAKE_SOURCE_DIR}/src/diff
  ${CMAKE_SOURCE_DIR}/src/preview
  ${CMAKE_SOURCE_DIR}/src/syntax
  ${CMAKE_SOURCE_DIR}/src/lang
  ${CMAKE_SOURCE_DIR}/src/cpp
  ${CMAKE_SOURCE_DIR}/src/rust
  ${CMAKE_SOURCE_DIR}/src/swift
  ${CMAKE_SOURCE_DIR}/src/js
  ${CMAKE_SOURCE_DIR}/src/py
  ${CMAKE_SOURCE_DIR}/src/go
  ${CMAKE_SOURCE_DIR}/src/ruby
  ${CMAKE_SOURCE_DIR}/src/git
  ${CMAKE_SOURCE_DIR}/src/review
)
target_link_libraries(hunk_core PUBLIC Qt6::Core)

set(HUNK_VIEW
  src/diff/DiffCanvas.cpp
  src/diff/DiffRender.cpp
  src/diff/DiffGutter.cpp
  src/diff/DiffAlign.cpp
  src/diff/DiffLoosePaint.cpp
  src/preview/MdGrab.cpp
  src/preview/MdView.cpp
  src/preview/MdPaint.cpp
  src/preview/MdEmbeds.cpp
  src/preview/MdRead.cpp
  src/preview/PicRead.cpp
  src/preview/PicInfo.cpp
  src/preview/PicJpeg.cpp
  src/preview/PicWebp.cpp
  src/preview/PicAvif.cpp
  src/preview/PicSvg.cpp
  src/preview/PicLoad.cpp
  src/preview/PicBand.cpp
  src/preview/PicZoom.cpp
  src/preview/PicFull.cpp
  src/preview/BinRead.cpp
  src/preview/BinCaption.cpp
  src/preview/NibFile.cpp
  src/preview/NibDict.cpp
  src/preview/NibNote.cpp
  src/preview/NibTree.cpp
  src/preview/BinBand.cpp
  src/preview/MdHtml.cpp
  src/preview/ManHtml.cpp
  src/preview/MdMark.cpp
  src/diff/DiffMd.cpp
  src/diff/DiffScroll.cpp
  src/diff/DiffInput.cpp
  src/diff/DiffHover.cpp
  src/diff/DiffReady.cpp
  src/diff/DiffName.cpp
  src/diff/DiffJump.cpp
  src/diff/DiffLink.cpp
  src/diff/DiffWiki.cpp
  src/diff/DiffPopup.cpp
  src/diff/DefPane.cpp
  src/diff/BlameMark.cpp
  src/diff/BlamePopup.cpp
  src/diff/BlameCopy.cpp
  src/diff/DiffBlameTip.cpp
  src/diff/DefCode.cpp
  src/diff/DiffTitle.cpp
  src/diff/DiffSplit.cpp
  src/diff/DiffSelect.cpp
  src/diff/DiffDrag.cpp
  src/diff/DiffCopy.cpp
  src/diff/DiffMark.cpp
  src/diff/DiffAll.cpp
  src/diff/DiffMove.cpp
  src/diff/DiffStep.cpp
  src/diff/DiffLine.cpp
  src/diff/DiffHeader.cpp
  src/diff/DiffMode.cpp
  src/diff/DiffNote.cpp
  src/diff/DiffPaint.cpp
  src/diff/DiffBits.cpp
  src/diff/DiffLay.cpp
  src/diff/DiffGuess.cpp
  src/diff/DiffFoldView.cpp
  src/diff/DiffLayout.cpp
  src/diff/DiffSide.cpp
  src/diff/DiffBlame.cpp
  src/diff/DiffBlameSize.cpp
  src/diff/DiffI18n.cpp
  src/diff/DiffSyntax.cpp
  src/diff/DiffClip.cpp
  src/diff/DiffColors.cpp
  src/git/GitLoad.cpp
  src/git/GitOpen.cpp
  src/git/GitRepo.cpp
  src/git/GitRename.cpp
  src/git/GitBlob.cpp
  src/git/GitBlame.cpp
  src/git/GitBlameLoad.cpp
  src/git/GitBlameFile.cpp
  src/git/GitLife.cpp
  src/git/GitLifeWalk.cpp
  src/git/GitDirty.cpp
  src/git/GitTone.cpp
  src/git/GitCmd.cpp src/git/GitFacts.cpp
  src/git/GitStamp.cpp
  src/git/GitFresh.cpp
  src/git/GitDiscard.cpp
  src/git/GitText.cpp
  src/git/GitRevert.cpp
  src/git/GitReload.cpp
  src/git/GitDrift.cpp
  src/git/GitRef.cpp
  src/git/GitRange.cpp
  src/git/GitLast.cpp
  src/git/GitToday.cpp
  src/git/GitProject.cpp
  src/git/GitPoint.cpp
  src/git/GitFork.cpp
  src/review/ReviewStore.cpp
  src/review/ReviewSync.cpp
  src/review/ReviewShift.cpp
  src/review/ReviewSpan.cpp
)
add_executable(hunk
  src/app/main.cpp
  src/app/Smoke.cpp
  src/window/MainWindow.cpp
  src/window/MainActions.cpp
  src/window/MainRecent.cpp
  src/app/BarIcon.cpp
  src/window/MainChrome.cpp
  src/window/MainAbout.cpp
  src/window/MainFilePane.cpp
  src/window/FileTree.cpp
  src/window/MainDir.cpp
  src/window/MainPathMenu.cpp
  src/window/MainTrash.cpp
  src/window/MainReveal.cpp
  src/window/MainCopyDiff.cpp
  src/window/MainBlame.cpp
  src/window/MainLife.cpp
  src/window/MainDiscard.cpp
  src/window/MainRevert.cpp
  src/window/MainTree.cpp
  src/window/MainList.cpp
  src/window/MainFeed.cpp
  src/window/MainTreePin.cpp
  src/window/MainHits.cpp
  src/window/MainHide.cpp
  src/window/MainNext.cpp
  src/window/MainSeen.cpp
  src/window/MainFileRow.cpp
  src/window/MainHeat.cpp
  src/window/MainNotes.cpp
  src/window/MainNoteList.cpp
  src/window/MainNoteKeep.cpp
  src/window/MainReview.cpp
  src/window/MainLoad.cpp
  src/window/MainJump.cpp
  src/window/MainPath.cpp
  src/window/MainRef.cpp
  src/window/MainRefShow.cpp
  src/window/MainRefFilter.cpp
  src/window/MainRefCopy.cpp
  src/window/MainWatch.cpp
  src/window/MainDisk.cpp
  src/window/MainDiskWalk.cpp
  src/window/MainDefer.cpp
  src/app/Theme.cpp
  src/window/MainTheme.cpp
  src/diff/DiffCanvas.cpp
  src/diff/DiffRender.cpp
  src/diff/DiffGutter.cpp
  src/diff/DiffAlign.cpp
  src/diff/DiffLoosePaint.cpp
  src/preview/MdGrab.cpp
  src/preview/MdView.cpp
  src/preview/MdPaint.cpp
  src/preview/MdEmbeds.cpp
  src/preview/MdRead.cpp
  src/preview/PicRead.cpp
  src/preview/PicInfo.cpp
  src/preview/PicJpeg.cpp
  src/preview/PicWebp.cpp
  src/preview/PicAvif.cpp
  src/preview/PicSvg.cpp
  src/preview/PicLoad.cpp
  src/preview/PicBand.cpp
  src/preview/PicZoom.cpp
  src/preview/PicFull.cpp
  src/preview/BinRead.cpp
  src/preview/BinCaption.cpp
  src/preview/NibFile.cpp
  src/preview/NibDict.cpp
  src/preview/NibNote.cpp
  src/preview/NibTree.cpp
  src/preview/BinBand.cpp
  src/preview/MdHtml.cpp
  src/preview/MdMark.cpp
  src/preview/ManHtml.cpp
  src/diff/DiffMd.cpp
  src/diff/DiffScroll.cpp
  src/diff/DiffInput.cpp
  src/diff/DiffHover.cpp
  src/diff/DiffReady.cpp
  src/diff/DiffName.cpp
  src/diff/DiffJump.cpp
  src/diff/DiffLink.cpp
  src/diff/DiffWiki.cpp
  src/diff/DiffPopup.cpp
  src/diff/DefPane.cpp
  src/diff/BlameMark.cpp
  src/diff/BlamePopup.cpp
  src/diff/BlameCopy.cpp
  src/diff/DiffBlameTip.cpp
  src/diff/DefCode.cpp
  src/diff/DiffTitle.cpp
  src/diff/DiffSplit.cpp
  src/diff/DiffSelect.cpp
  src/diff/DiffDrag.cpp
  src/diff/DiffCopy.cpp
  src/diff/DiffMark.cpp
  src/diff/DiffAll.cpp
  src/diff/DiffMove.cpp
  src/diff/DiffStep.cpp
  src/diff/DiffLine.cpp
  src/diff/DiffHeader.cpp
  src/diff/DiffMode.cpp
  src/diff/DiffNote.cpp
  src/diff/DiffPaint.cpp
  src/diff/DiffBits.cpp
  src/diff/DiffLay.cpp
  src/diff/DiffGuess.cpp
  src/diff/DiffFoldView.cpp
  src/diff/DiffLayout.cpp
  src/diff/DiffSide.cpp
  src/diff/DiffBlame.cpp
  src/diff/DiffBlameSize.cpp
  src/diff/DiffI18n.cpp
  src/diff/DiffSyntax.cpp
  src/diff/DiffClip.cpp
  src/diff/DiffColors.cpp
  src/git/GitLoad.cpp
  src/git/GitOpen.cpp
  src/git/GitRepo.cpp
  src/git/GitRename.cpp
  src/git/GitBlob.cpp
  src/git/GitBlame.cpp
  src/git/GitBlameLoad.cpp
  src/git/GitBlameFile.cpp
  src/git/GitLife.cpp
  src/git/GitLifeWalk.cpp
  src/git/GitDirty.cpp
  src/git/GitTone.cpp
  src/git/GitCmd.cpp src/git/GitFacts.cpp
  src/git/GitGrep.cpp
  src/git/GitStamp.cpp
  src/git/GitFresh.cpp
  src/git/GitDiscard.cpp
  src/git/GitText.cpp
  src/git/GitRevert.cpp
  src/git/GitReload.cpp
  src/git/GitDrift.cpp
  src/git/GitRef.cpp
  src/git/GitRange.cpp
  src/git/GitLast.cpp
  src/git/GitToday.cpp
  src/git/GitProject.cpp
  src/git/GitPoint.cpp
  src/git/GitFork.cpp
  src/review/ReviewStore.cpp
  src/review/ReviewSync.cpp
  src/review/ReviewShift.cpp
  src/review/ReviewSpan.cpp
)
add_library(hunk_magic_use INTERFACE)
target_include_directories(hunk_magic_use INTERFACE ${HUNK_MAGIC_INCLUDE})
target_link_libraries(hunk_magic_use INTERFACE ${HUNK_MAGIC_LINK})

function(hunk_need_magic target)
  target_link_libraries(${target} PRIVATE hunk_magic_use)
  add_dependencies(${target} hunk_libmagic)
endfunction()

function(hunk_copy_magic target)
  add_custom_command(TARGET ${target} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${HUNK_MAGIC_MGC} $<TARGET_FILE_DIR:${target}>/magic.mgc)
endfunction()

add_library(hunk_ui INTERFACE)
target_include_directories(hunk_ui INTERFACE
  ${cmark_gfm_SOURCE_DIR}/src
  ${cmark_gfm_BINARY_DIR}/src
  ${cmark_gfm_SOURCE_DIR}/extensions
)
target_compile_definitions(hunk_ui INTERFACE
  CMARK_GFM_STATIC_DEFINE
  CMARK_GFM_EXTENSIONS_STATIC_DEFINE
  HUNK_VERSION="${PROJECT_VERSION}"
)
target_link_libraries(hunk_ui INTERFACE
  hunk_core Qt6::Widgets Qt6::Concurrent Qt6::Svg Qt6::WebEngineWidgets qlementine
  libcmark-gfm-extensions_static libcmark-gfm_static webp avif
  hunk_magic_use
)
if(APPLE)
  target_link_libraries(hunk_ui INTERFACE "-framework AppKit")
endif()

target_link_libraries(hunk PRIVATE hunk_ui)
add_dependencies(hunk hunk_libmagic hunk_mandoc)

set_source_files_properties(icons/hunk.png PROPERTIES QT_RESOURCE_ALIAS hunk.png)
qt_add_resources(hunk hunk_icons PREFIX "/icons" FILES icons/hunk.png)

set_source_files_properties(third_party/markdown/github-light.css PROPERTIES QT_RESOURCE_ALIAS github-light.css)
set_source_files_properties(third_party/markdown/github-dark.css PROPERTIES QT_RESOURCE_ALIAS github-dark.css)
set_source_files_properties(third_party/markdown/highlight.js PROPERTIES QT_RESOURCE_ALIAS highlight.js)
set_source_files_properties(third_party/markdown/hl-light.css PROPERTIES QT_RESOURCE_ALIAS hl-light.css)
set_source_files_properties(third_party/markdown/hl-dark.css PROPERTIES QT_RESOURCE_ALIAS hl-dark.css)
set_source_files_properties(third_party/markdown/mermaid.js PROPERTIES QT_RESOURCE_ALIAS mermaid.js)
set_source_files_properties(third_party/man/man.css PROPERTIES QT_RESOURCE_ALIAS man.css)
qt_add_resources(hunk hunk_md PREFIX "/md" FILES
  third_party/markdown/github-light.css
  third_party/markdown/github-dark.css
  third_party/markdown/highlight.js
  third_party/markdown/hl-light.css
  third_party/markdown/hl-dark.css
  third_party/markdown/mermaid.js
  third_party/man/man.css
)

if(APPLE)
  configure_file(icons/Info.plist.in ${CMAKE_BINARY_DIR}/Info.plist @ONLY)
  target_sources(hunk PRIVATE src/app/MacIcon.mm icons/hunk.icns)
  set_source_files_properties(icons/hunk.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
  set_target_properties(hunk PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_INFO_PLIST ${CMAKE_BINARY_DIR}/Info.plist
    MACOSX_BUNDLE_ICON_FILE hunk.icns
  )
  add_custom_command(TARGET hunk POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_BUNDLE_DIR:hunk>/Contents/Resources
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${HUNK_MAGIC_MGC} $<TARGET_BUNDLE_DIR:hunk>/Contents/Resources/magic.mgc
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${HUNK_MANDOC} $<TARGET_BUNDLE_DIR:hunk>/Contents/MacOS/mandoc
    COMMAND ${CMAKE_COMMAND} -E rm -f ${CMAKE_BINARY_DIR}/hunk
    COMMAND ${CMAKE_COMMAND} -E create_symlink hunk.app/Contents/MacOS/hunk ${CMAKE_BINARY_DIR}/hunk
  )
else()
  hunk_copy_magic(hunk)
  add_custom_command(TARGET hunk POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${HUNK_MANDOC} $<TARGET_FILE_DIR:hunk>/mandoc
  )
endif()

include(GNUInstallDirs)
install(TARGETS hunk
  BUNDLE DESTINATION .
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
if(APPLE)
  install(FILES ${HUNK_MAGIC_MGC} DESTINATION hunk.app/Contents/Resources)
  install(PROGRAMS ${HUNK_MANDOC} DESTINATION hunk.app/Contents/MacOS)
else()
  install(FILES ${HUNK_MAGIC_MGC} DESTINATION ${CMAKE_INSTALL_BINDIR})
  install(PROGRAMS ${HUNK_MANDOC} DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
if(UNIX AND NOT APPLE)
  install(FILES icons/hunk.desktop DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications)
  install(DIRECTORY icons/hicolor DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons)
endif()

add_executable(hunk_test
  tests/parse_test.cpp
  tests/revert_test.cpp
  tests/file_test.cpp
  tests/fold_test.cpp
  tests/loose_test.cpp
  tests/gap_test.cpp
  tests/review_test.cpp
  tests/shift_test.cpp
  tests/ruby_test.cpp
  tests/ruby_prior.cpp
  tests/ruby_pick.cpp
  tests/ruby_view.cpp
  tests/ruby_ivar.cpp
  tests/ruby_forward.cpp
  tests/ruby_name.cpp
  tests/ruby_hash.cpp
  tests/ruby_local.cpp
  tests/ruby_group.cpp
  tests/ruby_like.cpp
  tests/ruby_let.cpp
  tests/ruby_grape.cpp
  tests/ruby_helpers.cpp
  tests/ruby_recv.cpp
  tests/ruby_type.cpp
  tests/ruby_prec.cpp
  tests/ruby_scope.cpp
  tests/ruby_use.cpp
  tests/ruby_hook.cpp
  tests/ruby_define.cpp
  tests/find_test.cpp
  tests/env_nav.cpp
  tests/cpp_nav.cpp
  tests/i18n_test.cpp
  tests/rust_nav.cpp
  tests/swift_nav.cpp
  tests/js_nav.cpp
  tests/py_nav.cpp
  tests/go_nav.cpp
  tests/def_code.cpp
  tests/nib_test.cpp
  src/preview/NibFile.cpp
  src/preview/NibDict.cpp
  src/preview/NibNote.cpp
  src/preview/NibTree.cpp
  src/review/ReviewStore.cpp
  src/review/ReviewSync.cpp
  src/review/ReviewShift.cpp
  src/review/ReviewSpan.cpp
)
target_link_libraries(hunk_test PRIVATE hunk_core Qt6::Core)

add_executable(hunk_syntax tests/syntax_test.cpp tests/md_test.cpp tests/man_test.cpp tests/emph_test.cpp tests/env_test.cpp
  tests/erb_test.cpp tests/embed_test.cpp tests/tag_test.cpp tests/toml_test.cpp tests/pbx_test.cpp tests/strings_test.cpp
  src/diff/DiffWiki.cpp src/preview/ManHtml.cpp src/preview/MdEmbeds.cpp)
target_link_libraries(hunk_syntax PRIVATE hunk_core Qt6::Core)
add_dependencies(hunk_syntax hunk_mandoc)
add_custom_command(TARGET hunk_syntax POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different ${HUNK_MANDOC} $<TARGET_FILE_DIR:hunk_syntax>/mandoc
)

add_executable(hunk_pic tests/pic_test.cpp src/preview/PicRead.cpp src/preview/PicInfo.cpp src/preview/PicJpeg.cpp
  src/preview/PicWebp.cpp src/preview/PicAvif.cpp src/preview/PicSvg.cpp
  src/preview/PicLoad.cpp src/git/GitText.cpp src/git/GitCmd.cpp src/git/GitFacts.cpp src/git/GitFork.cpp src/git/GitPoint.cpp
  src/diff/DiffColors.cpp)
target_link_libraries(hunk_pic PRIVATE hunk_core Qt6::Gui Qt6::Svg webp avif)

add_executable(hunk_bin tests/bin_test.cpp src/preview/BinRead.cpp src/preview/BinCaption.cpp
  src/preview/NibFile.cpp src/preview/NibDict.cpp src/preview/NibNote.cpp src/preview/NibTree.cpp src/preview/PicJpeg.cpp
  src/preview/PicWebp.cpp src/preview/PicAvif.cpp src/preview/PicSvg.cpp src/preview/PicLoad.cpp
  src/git/GitText.cpp src/git/GitCmd.cpp src/git/GitFacts.cpp src/git/GitFork.cpp src/git/GitPoint.cpp src/diff/DiffColors.cpp)
target_link_libraries(hunk_bin PRIVATE hunk_core Qt6::Gui Qt6::Svg webp avif)
hunk_need_magic(hunk_bin)
hunk_copy_magic(hunk_bin)

add_executable(hunk_fork tests/fork_test.cpp tests/fork_repo.cpp src/git/GitCmd.cpp src/git/GitFacts.cpp src/git/GitFork.cpp src/git/GitPoint.cpp)
target_include_directories(hunk_fork PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(hunk_fork PRIVATE hunk_core Qt6::Core)

add_executable(hunk_blame tests/blame_test.cpp src/git/GitBlame.cpp src/git/GitBlameLoad.cpp src/git/GitBlameFile.cpp
  src/git/GitTone.cpp
  src/git/GitCmd.cpp src/git/GitFacts.cpp src/git/GitFork.cpp src/git/GitPoint.cpp
  src/diff/BlameMark.cpp src/diff/BlamePopup.cpp src/diff/BlameCopy.cpp src/diff/DiffColors.cpp)
target_link_libraries(hunk_blame PRIVATE hunk_core Qt6::Widgets)

get_target_property(HUNK_UI_SOURCES hunk SOURCES)
list(FILTER HUNK_UI_SOURCES EXCLUDE REGEX "(^|/)src/app/(main|Smoke)\\.cpp$")
add_executable(hunk_size tests/blame_size.cpp ${HUNK_UI_SOURCES})
target_link_libraries(hunk_size PRIVATE hunk_ui)
add_dependencies(hunk_size hunk_libmagic)
hunk_copy_magic(hunk_size)

add_executable(hunk_gutter tests/gutter_test.cpp ${HUNK_VIEW})
target_link_libraries(hunk_gutter PRIVATE hunk_ui)
add_dependencies(hunk_gutter hunk_libmagic hunk_mandoc)
hunk_copy_magic(hunk_gutter)
add_custom_command(TARGET hunk_gutter POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different ${HUNK_MANDOC} $<TARGET_FILE_DIR:hunk_gutter>/mandoc
)

add_executable(hunk_life tests/life_test.cpp src/git/GitLife.cpp src/git/GitLifeWalk.cpp src/git/GitDirty.cpp
  src/git/GitCmd.cpp src/git/GitFacts.cpp src/git/GitFork.cpp src/git/GitPoint.cpp)
target_link_libraries(hunk_life PRIVATE hunk_core Qt6::Core)

add_executable(hunk_day tests/day_test.cpp src/git/GitCmd.cpp src/git/GitFacts.cpp src/git/GitToday.cpp src/git/GitDiscard.cpp src/git/GitText.cpp
  src/git/GitRevert.cpp
  src/git/GitReload.cpp src/git/GitFork.cpp src/git/GitPoint.cpp src/git/GitProject.cpp src/git/GitFresh.cpp)
target_link_libraries(hunk_day PRIVATE hunk_core Qt6::Core)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(hunk_core PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_options(hunk PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_options(hunk_test PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_options(hunk_syntax PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_options(hunk_pic PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_options(hunk_bin PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_options(hunk_fork PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_options(hunk_blame PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_options(hunk_size PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_options(hunk_gutter PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_options(hunk_life PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_options(hunk_day PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_test(NAME parse COMMAND hunk_test)
add_test(NAME syntax COMMAND hunk_syntax)
add_test(NAME pic COMMAND hunk_pic)
add_test(NAME bin COMMAND hunk_bin)
add_test(NAME fork COMMAND hunk_fork)
add_test(NAME blame COMMAND hunk_blame)
add_test(NAME blame_size COMMAND hunk_size)
add_test(NAME gutter COMMAND hunk_gutter)
add_test(NAME life COMMAND hunk_life)
add_test(NAME day COMMAND hunk_day)

