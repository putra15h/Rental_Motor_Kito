# Kito Rental Motor

Aplikasi desktop manajemen rental motor (Qt 6 / C++ / SQL Server).

## Fitur
Dashboard, Data Motor (+foto), Penyewaan, Pengembalian + denda, Nota/PDF, Laporan Bulanan,
Peta & Pelacakan GPS.

### Fitur tambahan (di luar soal)
1. **Login admin** + ganti password (hash SHA-256). Akun awal: `admin` / `admin123`.
2. **Ekspor data ke CSV** (motor & penyewaan) lewat menu *Alat*.
(Sudah ada pula: pelacakan GPS real-time di peta dan pesan dialog kustom.)

## Menjalankan
1. Jalankan `database/RentalMotorKito.sql` di SSMS (lihat `database/README_DATABASE.md`).
2. Buka `CMakeLists.txt` di Qt Creator (Qt 6.10, MinGW), pilih kit **Release**, Build & Run.

## Membuat installer
1. Build Release → jalankan `installer/deploy.bat` (membuat folder `dist/` via windeployqt).
2. Buka `installer/RentalMotor.iss` di Inno Setup → Compile → `installer/Output/RentalMotorKito_Setup.exe`.
