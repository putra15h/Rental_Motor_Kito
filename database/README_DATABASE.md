# Database SQL Server (SSMS) — Rental Motor Kito

## 1. Buat database
1. Buka **SQL Server Management Studio (SSMS)** → connect ke server Anda.
2. `File > Open > File...` → pilih `database/RentalMotorKito.sql`.
3. Klik **Execute** (F5). Script aman dijalankan berulang kali.

Hasilnya: database `RentalMotorKito` berisi tabel `motor`, `penyewaan`, `gps_lokasi`,
`gps_riwayat`, view `vw_PenyewaanDetail` & `vw_LaporanBulanan`, procedure
`sp_UpdateLokasiGPS`, plus 5 motor contoh lengkap dengan posisi GPS.

## 2. Hubungkan aplikasi
Saat pertama dijalankan, aplikasi membuat file **`koneksi.ini`** di folder `RentalMotor.exe`:

```ini
[General]
Server=localhost
Instance=SQLEXPRESS
Database=RentalMotorKito
WindowsAuth=true
User=sa
Password=
Driver=
```
- `Server` + `Instance` = "Server name" di jendela connect SSMS (contoh `localhost\SQLEXPRESS` → Server=`localhost`, Instance=`SQLEXPRESS`).
  Untuk instance default (tanpa nama), kosongkan `Instance`.
- `WindowsAuth=false` → login SQL Server memakai `User` & `Password`.
- `Driver` kosong = otomatis (ODBC Driver 18/17 atau "SQL Server").
Ubah nilainya bila perlu, lalu jalankan ulang aplikasi.
Jika memakai SQL login, pastikan *SQL Server and Windows Authentication mode* aktif dan TCP/IP diaktifkan
di SQL Server Configuration Manager.

## 3. Alat GPS tracker (opsional)
Tracker/server GPS cukup memanggil:
```sql
EXEC dbo.sp_UpdateLokasiGPS @motor_id = 1, @latitude = -6.2088, @longitude = 106.8456, @kecepatan = 32;
```
Halaman **Pelacakan GPS** di aplikasi memuat ulang otomatis tiap 5 detik.
