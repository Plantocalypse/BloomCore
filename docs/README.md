# BloomCore 0.1.0

Library native terpisah (`libBloomCore.so`). Tidak mengubah `libPVZ2.so`.

## Status fitur
| Fitur | Status | Catatan |
|---|---|---|
| Logging dan error handling | Berfungsi | `log.h`, `result.h` |
| Native Function Integration | Sebagian | Cari modul, build ID, simbol ekspor, cek alamat. **Belum ada hooking** |
| Cross-Version Compatibility | Berfungsi (database kosong) | Offset per build ID harus kamu isi sendiri |
| Custom Object Factory | Berfungsi, mandiri | Objek milik BloomCore, bukan objek PvZ2 |
| Runtime Class Extension | Prototipe | Side table; butuh hook destructor untuk `release()` |
| Animation Controller | Berfungsi, mandiri | Hanya waktu, state, event. Belum tersambung ke animasi game |
| Resource Registration | Prototipe | Tabel milik BloomCore, game belum tahu |
| OBB Integration | Prototipe | Baru parsing nama file OBB; isi OBB belum dibaca |
| Custom Rendering | Belum dibuat | Perlu RE fungsi render game |
| Debugging | Sebagian | Log ke logcat/file, `bloom_probe()`. Belum ada crash handler |

## Modul (`include/bloomcore/`, implementasi di `src/`)
- `export.h`: visibilitas simbol.
- `result.h`: `Status` dan `Result<T>`.
- `log.h`: `BLOOM_LOGI(...)`, `setLogLevel`, `setLogFile`.
- `module.h`: `findModule`, `codeAddress`, `findSymbol`.
- `compat.h`: `CompatDatabase`. Build tak dikenal menghasilkan `Unsupported`.
- `factory.h`: `Factory::add` / `create`.
- `extension.h`: `ExtensionStore::set` / `get` / `release`.
- `animation.h`: `addClip`, `addEvent`, `play`, `update(detik)`. Tidak thread-safe.
- `resources.h`: `ResourceRegistry` (tidak thread-safe), `parseObbName`.
- `api.h`: fungsi C `bloom_version`, `bloom_probe`.

## Build dan tes di Linux
    cmake -S . -B build/host && cmake --build build/host
    ctest --test-dir build/host --output-on-failure

## Build Android
    ANDROID_NDK_HOME=/path/ke/ndk ./build_android.sh
Hasil: `build/<abi>/libBloomCore.so`.

## Memuat di game
1. Salin `.so` ke `lib/<abi>/` di APK, sesuai ABI yang sudah ada di APK.
2. Tambahkan `System.loadLibrary("BloomCore")` (lewat smali) di activity awal.
3. Build ulang dan tanda tangani APK. Backup save dulu, karena beda tanda tangan
   biasanya mengharuskan uninstall versi asli.
4. Cek: `adb logcat -s BloomCore`. Harus muncul "BloomCore 0.1.0 loaded".

Untuk melihat build ID game, panggil `bloom_probe("libPVZ2.so")` **setelah** game
memuat library-nya (sesuaikan huruf besar/kecil dengan nama file di APK).

## Database offset
    build <buildid dari bloom_probe>
    NamaFungsi 0x123456
Jangan pakai angka itu; itu cuma contoh format.

## Tahap berikutnya
1. Uji muat di HP, catat build ID.
2. Tambah backend hook (mis. Dobby atau ShadowHook).
3. RE satu fungsi target (Ghidra/IDA), verifikasi, baru di-hook.
4. Sambungkan extension, animation, resource ke hook tersebut.
5. Rendering dan OBB.
