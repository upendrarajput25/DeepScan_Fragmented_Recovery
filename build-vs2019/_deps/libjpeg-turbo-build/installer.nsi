!include x64.nsh
Name "DeepScanRecover SDK for Visual C++ 64-bit"
OutFile "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\${BUILDDIR}DeepScanRecover-3.0.3-vc64.exe"
InstallDir "c:\DeepScanRecover64"

SetCompressor bzip2

Page directory
Page instfiles

UninstPage uninstConfirm
UninstPage instfiles

Section "DeepScanRecover SDK for Visual C++ 64-bit (required)"
!ifdef WIN64
	${If} ${RunningX64}
	${DisableX64FSRedirection}
	${Endif}
!endif
	SectionIn RO
!ifdef GCC
	IfFileExists $SYSDIR/libturbojpeg.dll exists 0
!else
	IfFileExists $SYSDIR/turbojpeg.dll exists 0
!endif
	goto notexists
	exists:
!ifdef GCC
	MessageBox MB_OK "An existing version of the DeepScanRecover SDK for Visual C++ 64-bit is already installed.  Please uninstall it first."
!else
	MessageBox MB_OK "An existing version of the DeepScanRecover SDK for Visual C++ 64-bit or the TurboJPEG SDK is already installed.  Please uninstall it first."
!endif
	quit

	notexists:
	SetOutPath $SYSDIR
!ifdef GCC
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\libturbojpeg.dll"
!else
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\${BUILDDIR}turbojpeg.dll"
!endif
	SetOutPath $INSTDIR\bin
!ifdef GCC
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\libturbojpeg.dll"
!else
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\${BUILDDIR}turbojpeg.dll"
!endif
!ifdef GCC
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\libjpeg-62.dll"
!else
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\${BUILDDIR}jpeg62.dll"
!endif
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\${BUILDDIR}cjpeg.exe"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\${BUILDDIR}djpeg.exe"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\${BUILDDIR}jpegtran.exe"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\${BUILDDIR}tjbench.exe"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\${BUILDDIR}rdjpgcom.exe"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\${BUILDDIR}wrjpgcom.exe"
	SetOutPath $INSTDIR\lib
!ifdef GCC
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\libturbojpeg.dll.a"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\libturbojpeg.a"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\libjpeg.dll.a"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\libjpeg.a"
!else
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\${BUILDDIR}turbojpeg.lib"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\${BUILDDIR}turbojpeg-static.lib"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\${BUILDDIR}jpeg.lib"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\${BUILDDIR}jpeg-static.lib"
!endif
	SetOutPath $INSTDIR\lib\pkgconfig
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\pkgscripts\libjpeg.pc"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\pkgscripts\libturbojpeg.pc"
	SetOutPath $INSTDIR\lib\cmake\DeepScanRecover
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\pkgscripts\DeepScanRecoverConfig.cmake"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\pkgscripts\DeepScanRecoverConfigVersion.cmake"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\win\DeepScanRecoverTargets.cmake"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\win\DeepScanRecoverTargets-release.cmake"
!ifdef JAVA
	SetOutPath $INSTDIR\classes
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\java\turbojpeg.jar"
!endif
	SetOutPath $INSTDIR\include
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-build\jconfig.h"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\jerror.h"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\jmorecfg.h"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\jpeglib.h"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\turbojpeg.h"
	SetOutPath $INSTDIR\doc
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\README.ijg"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\README.md"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\LICENSE.md"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\example.c"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\libjpeg.txt"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\structure.txt"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\usage.txt"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\wizard.txt"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\tjexample.c"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\java\TJExample.java"
!ifdef GCC
	SetOutPath $INSTDIR\man\man1
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\cjpeg.1"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\djpeg.1"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\jpegtran.1"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\rdjpgcom.1"
	File "D:/Agy_Deepscan/DeepScanRecover/build-vs2019/_deps/libjpeg-turbo-src\wrjpgcom.1"
!endif

	WriteRegStr HKLM "SOFTWARE\DeepScanRecover64 3.0.3" "Install_Dir" "$INSTDIR"

	WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\DeepScanRecover64 3.0.3" "DisplayName" "DeepScanRecover SDK v3.0.3 for Visual C++ 64-bit"
	WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\DeepScanRecover64 3.0.3" "UninstallString" '"$INSTDIR\uninstall_3.0.3.exe"'
	WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\DeepScanRecover64 3.0.3" "NoModify" 1
	WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\DeepScanRecover64 3.0.3" "NoRepair" 1
	WriteUninstaller "uninstall_3.0.3.exe"
SectionEnd

Section "Uninstall"
!ifdef WIN64
	${If} ${RunningX64}
	${DisableX64FSRedirection}
	${Endif}
!endif

	SetShellVarContext all

	DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\DeepScanRecover64 3.0.3"
	DeleteRegKey HKLM "SOFTWARE\DeepScanRecover64 3.0.3"

!ifdef GCC
	Delete $INSTDIR\bin\libjpeg-62.dll
	Delete $INSTDIR\bin\libturbojpeg.dll
	Delete $SYSDIR\libturbojpeg.dll
	Delete $INSTDIR\lib\libturbojpeg.dll.a
	Delete $INSTDIR\lib\libturbojpeg.a
	Delete $INSTDIR\lib\libjpeg.dll.a
	Delete $INSTDIR\lib\libjpeg.a
!else
	Delete $INSTDIR\bin\jpeg62.dll
	Delete $INSTDIR\bin\turbojpeg.dll
	Delete $SYSDIR\turbojpeg.dll
	Delete $INSTDIR\lib\jpeg.lib
	Delete $INSTDIR\lib\jpeg-static.lib
	Delete $INSTDIR\lib\turbojpeg.lib
	Delete $INSTDIR\lib\turbojpeg-static.lib
!endif
	Delete $INSTDIR\lib\pkgconfig\libjpeg.pc
	Delete $INSTDIR\lib\pkgconfig\libturbojpeg.pc
	Delete $INSTDIR\lib\cmake\DeepScanRecover\DeepScanRecoverConfig.cmake
	Delete $INSTDIR\lib\cmake\DeepScanRecover\DeepScanRecoverConfigVersion.cmake
	Delete $INSTDIR\lib\cmake\DeepScanRecover\DeepScanRecoverTargets.cmake
	Delete $INSTDIR\lib\cmake\DeepScanRecover\DeepScanRecoverTargets-release.cmake
!ifdef JAVA
	Delete $INSTDIR\classes\turbojpeg.jar
!endif
	Delete $INSTDIR\bin\cjpeg.exe
	Delete $INSTDIR\bin\djpeg.exe
	Delete $INSTDIR\bin\jpegtran.exe
	Delete $INSTDIR\bin\tjbench.exe
	Delete $INSTDIR\bin\rdjpgcom.exe
	Delete $INSTDIR\bin\wrjpgcom.exe
	Delete $INSTDIR\include\jconfig.h
	Delete $INSTDIR\include\jerror.h
	Delete $INSTDIR\include\jmorecfg.h
	Delete $INSTDIR\include\jpeglib.h
	Delete $INSTDIR\include\turbojpeg.h
	Delete $INSTDIR\uninstall_3.0.3.exe
	Delete $INSTDIR\doc\README.ijg
	Delete $INSTDIR\doc\README.md
	Delete $INSTDIR\doc\LICENSE.md
	Delete $INSTDIR\doc\example.c
	Delete $INSTDIR\doc\libjpeg.txt
	Delete $INSTDIR\doc\structure.txt
	Delete $INSTDIR\doc\usage.txt
	Delete $INSTDIR\doc\wizard.txt
	Delete $INSTDIR\doc\tjexample.c
	Delete $INSTDIR\doc\TJExample.java
!ifdef GCC
	Delete $INSTDIR\man\man1\cjpeg.1
	Delete $INSTDIR\man\man1\djpeg.1
	Delete $INSTDIR\man\man1\jpegtran.1
	Delete $INSTDIR\man\man1\rdjpgcom.1
	Delete $INSTDIR\man\man1\wrjpgcom.1
!endif

	RMDir "$INSTDIR\include"
	RMDir "$INSTDIR\lib\pkgconfig"
	RMDir "$INSTDIR\lib\cmake\DeepScanRecover"
	RMDir "$INSTDIR\lib\cmake"
	RMDir "$INSTDIR\lib"
	RMDir "$INSTDIR\doc"
!ifdef GCC
	RMDir "$INSTDIR\man\man1"
	RMDir "$INSTDIR\man"
!endif
!ifdef JAVA
	RMDir "$INSTDIR\classes"
!endif
	RMDir "$INSTDIR\bin"
	RMDir "$INSTDIR"

SectionEnd
