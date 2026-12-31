# Framework modding (branch mod-framework)

## Status
| Fitur | Status |
|---|---|
| Crash logger | Jalan (dites di Linux, belum di HP). Hanya mencatat, game tetap force close |
| Build ID libPVZ2 otomatis | Dibuat, belum dites di HP |
| Null-asset bypass | Kerangka. Butuh offset dan verifikasi signature |
| ActionCustomSummon / Projectile | Logika dan parameter saja. Belum terdaftar di game |

## File di HP
Folder: `/sdcard/Android/data/<package>/files/`
- `pvz2_mod_log.txt`: ditulis otomatis
- `bloom_offsets.txt`: kamu isi
- `bloom_fallback.txt`: opsional, satu nama aset pengganti yang sejenis

Format offset:

    build <buildId dari log START>
    AssetLoad_ptr_cstr 0x<offset hasil RE>

ARMv7 mode Thumb: offset harus ditambah 1.

## Yang perlu dicari di libPVZ2.so
1. Fungsi load aset (signature harus cocok, lihat `src/runtime_android.cpp`).
2. Pendaftaran class refleksi (supaya objclass baru dan propertinya terbaca).
3. Spawn zombie, jumlah lane, posisi zombie.
4. Tembak proyektil dan event frame animasi.

Nomor 2-4 lalu dipakai untuk mengimplementasikan `GameBridge` (`actions.h`).

## JSON
Lihat `examples/actions.json`. Aksi dirujuk dari properti zombie dengan
`RTID(AnubisSummon@ZombieActions)`, bukan ditulis langsung di ZombieTypes.
Cocokkan nama field daftar aksinya dengan file JSON milikmu.

## Hook
Memakai And64InlineHook (MIT), hanya arm64-v8a. Dobby tidak lolos build dengan NDK.
Di armeabi-v7a hook tidak aktif.

## Log error dari game
Hook di `0x14d5544` untuk build `e90f9fb3...3f2` saja (hasil analisis statis, belum
dites di HP). Pesan berisi 'not found', 'Failed', dll. ditulis dengan awalan `GAME:`.
Ini hanya mencatat, tidak mencegah force close.
