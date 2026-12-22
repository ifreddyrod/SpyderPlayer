# Used both during initial configuration and by qmake -E at build time.
SPYDER_GENERATING = 1
SPYDER_ROOT = $$clean_path($$PWD/..)
isEmpty(RELEASE_CHANNEL): include(../version.pri)

BUILD_NUMBER = 0
BUILD_HASH = unknown
BUILD_BRANCH = archive
MAIN_NUMBER = 0
exists("$$SPYDER_ROOT/.git") {
    git_cmd = git -C $$system_quote($$system_path($$SPYDER_ROOT))
    revision = $$system($$git_cmd rev-parse --short=10 HEAD)
    !isEmpty(revision) {
        BUILD_HASH = $$revision
        BUILD_BRANCH = $$system($$git_cmd branch --show-current)
        isEmpty(BUILD_BRANCH): BUILD_BRANCH = detached
        # Only allow simple characters from a ref name into the C++ literal.
        BUILD_BRANCH = $$replace(BUILD_BRANCH, [^a-zA-Z0-9_./-], _)
        shallow = $$system($$git_cmd rev-parse --is-shallow-repository)
        equals(shallow, false) {
            BUILD_NUMBER = $$system($$git_cmd rev-list --count HEAD)
            MAIN_NUMBER = $$system($$git_cmd rev-list --first-parent --count HEAD)
            isEmpty(BUILD_NUMBER)|isEmpty(MAIN_NUMBER): error(Cannot count Git commits)
        }
    }
}

DISPLAY_VERSION = $$VERSION
equals(BUILD_NUMBER, 0) {
    DISPLAY_VERSION = $${VERSION}-dev.0
    warning(Full Git history unavailable. Using a development build with count zero.)
} else:!equals(BUILD_BRANCH, main) {
    DISPLAY_VERSION = $${VERSION}-dev.$${BUILD_NUMBER}
} else:!equals(RELEASE_CHANNEL, stable) {
    DISPLAY_VERSION = $${VERSION}-$${RELEASE_CHANNEL}.$${MAIN_NUMBER}
}

lines = "$${LITERAL_HASH}pragma once"
lines += "$${LITERAL_HASH}define APP_VERSION \"$${DISPLAY_VERSION}\""
lines += "$${LITERAL_HASH}define APP_BUILD_NUMBER $$BUILD_NUMBER"
lines += "$${LITERAL_HASH}define APP_GIT_HASH \"$${BUILD_HASH}\""
lines += "$${LITERAL_HASH}define APP_GIT_BRANCH \"$${BUILD_BRANCH}\""
lines += "$${LITERAL_HASH}define APP_RELEASE_STAGE \"$${RELEASE_CHANNEL}\""
# qmake write_file preserves the timestamp when the contents are identical.
!write_file($$OUT_PWD/SpyderVersion.h, lines): error(Cannot write SpyderVersion.h)
