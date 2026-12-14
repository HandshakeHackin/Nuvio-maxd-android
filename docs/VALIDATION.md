# Android TV 0.3.0 development validation

Recorded 2026-12-14. Upstream baseline: PS5 `v1.0.1.4-native-experimental`, commit `72dd90e1cb67a442c0d5d41a32ae80a923e1f425`. Android version code 3 uses an independent package, release history and update feed.

| Check | Observed result |
| --- | --- |
| Shared service suites | All 19 pass, including 91 account tests, portable crypto/Drive/portal/TVDB cases, combined TV, public TV catalogue, people, certifications and standalone provider provenance/protocol |
| Android dispatcher | 54 media/catalog/library/live/IPTV/server/torrent checks pass; includes verified owned web-seed bytes |
| New Android features | 44 checks pass: consent, combined origins, favorites, channel edits/groups, refresh deferral, bulk history, membership, encrypted private playlist backup and restore preserving newer progress |
| Account boundary | 21 checks pass: revoked identity, Guest/pending/verified storage isolation, foreign backup rejection and stale-context rejection |
| Android JVM suite | All 30 tests pass, including 11 update/integrity cases and Thai/Unicode subtitle decoding |
| Build and lint | `testDebugUnitTest lintDebug assembleDebug` passes for ARM64, ARMv7 and x86-64; lint has zero errors |
| APK packaging | Version 0.3.0-dev (3), minimum API 26, valid APK v2 signature, three native core ABIs, 16 KiB core load alignment and all 20 hash-matched standalone provider assets |
| Emulator smoke | Android API 26 at 1280×720: fresh install, JNI/resource initialization, version dialog, Guest home, D-pad focus/scroll and Live TV screen with free TV/import/portal controls observed |
| Source provenance | 277 imported files recorded; seven explicit Android adaptations; APK runtime/config/provider assets checked against the imported source |

The provider runtime fixture initially exceeded its wall-clock budget during concurrent native builds. It passed with reserved CPU and subsequently passed in the final shared-suite run. No production timeout was relaxed.

Physical TV HDR/audio/remote behavior, real accounts/providers and a user-owned Google OAuth registration require acceptance testing. New Android-specific messages may use English fallback. Production signing is not configured; the development certificate is not a stable update key. Android may require removing an older development build when certificates differ.

---

## Historical 0.2.0 evidence

# Android TV 0.2.0 development validation

Recorded 2026-11-15. PS5 service-source baseline: `441054bbbeff490df1c0e03ac18ed295f72aff65` (1.0.0.11). Android integration source is on `android-tv/bootstrap`; see [PR #1 and its checks](https://github.com/HandshakeHackin/Nuvio-maxd-android/pull/1).

| Check | Observed result |
| --- | --- |
| Imported shared-service regressions | All 13 suites pass: live TV, live guide, IPTV library, episode/timings, connected services, tracking, media servers, Plex, instant playback, series updates, trailers, account/watch sync and providers |
| Android JVM regressions | 26 tests pass: updater/integrity, profile/settings ordering, verified-storage transitions, transport headers, PCM/downmix/night mode and autoplay/skip flow |
| Android dispatcher and torrent-reader fixture | 54 calls pass, including actual owned web-seed bytes across piece boundaries/EOF, disabled-P2P rejection and stale-profile rejection |
| Android account-boundary fixture | 18 calls pass against local HTTPS: pair, revoke a session, preserve Guest data, isolate an unverified login, preserve verified account settings and reject stale requests |
| Debug checks | `testDebugUnitTest lintDebug assembleDebug` passes for ARM64, ARMv7 and x86-64 |
| Release checks | `lintRelease assembleRelease` passes for all three ABIs; release APK remains unsigned in this workspace |
| APK inspection | Development package/version/API/launcher checked; APK v2 signature verified; all expected core/VLC libraries present; 16 KiB APK alignment checked and 64-bit native LOAD segments use 16 KiB alignment |
| GitHub clean build | Full native dependency/service/bridge/Android pipeline passed for the main port commit; final follow-up status is linked from PR #1 |
| AOSP Android API 26 x86-64 VM, 1280×720 | Guest launch → local addon catalog → title details → source selection → Media3 H.264/AAC 320×180 test video; actual first-frame callback and screenshot observed, HTTP range seeking (206), pause and a 52.794-second resume position saved |

The VM used a generated colour-pattern video and sine wave served by a local fixture. No personal Nuvio, tracker, debrid, IPTV or media-server account was used. The API 35 VM initialized the app/core, but its system UI became unresponsive under software emulation; it is not used as playback acceptance evidence. The API 26 phone-system VM used a landscape TV display profile and explicit app launch; it does not establish TV launcher, remote, HDMI, audio receiver or decoder-capacity behavior on real hardware.

Physical Android TV testing remains required for the [acceptance checklist](TESTING.md): live-account interoperability, codecs/ASS/PGS across files, HDR/SDR output, surround/passthrough and sync, display switching, four-screen capacity, real-peer DHT/UPnP, LAN Web Drop, supported controller lights and a signed N-to-N+1 installation. The stable feed remains `latest: null`; no stable Android release is published by this work.
