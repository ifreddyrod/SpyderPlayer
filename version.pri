# Edit these only when changing the release target.
VERSION = 1.0.0
RELEASE_CHANNEL = beta
!equals(RELEASE_CHANNEL, beta):!equals(RELEASE_CHANNEL, rc):!equals(RELEASE_CHANNEL, stable): error(Unsupported release channel)

# Bootstrap the header before qmake scans C++ includes for dependencies.
# The build rule reevaluates the same generator even after Git-only changes.
isEmpty(SPYDER_GENERATING) {
    INCLUDEPATH += "$$OUT_PWD"
    include(scripts/generate-version.pri)
    version_header.target = SpyderVersion.h
    version_header.CONFIG += phony
    win32: version_sink = NUL
    else: version_sink = /dev/null
    version_header.commands = $(QMAKE) -E $$shell_quote($$shell_path($$PWD/scripts/generate-version.pri)) > $$version_sink
    QMAKE_EXTRA_TARGETS += version_header
}
