/* =====================================================================
   RENTAL MOTOR KITO  -  Script Database SQL Server (SSMS)
   ---------------------------------------------------------------------
   Cara pakai:
     1. Buka SQL Server Management Studio (SSMS) dan connect ke server Anda.
     2. File > Open > File...  pilih script ini.
     3. Klik Execute (F5). Script aman dijalankan berulang kali
        (tidak menghapus data yang sudah ada).
   Isi:
     - Database  : RentalMotorKito
     - Tabel     : motor, penyewaan, gps_lokasi, gps_riwayat
     - View      : vw_PenyewaanDetail, vw_LaporanBulanan
     - Procedure : sp_UpdateLokasiGPS (dipakai aplikasi & alat GPS tracker)
     - Data awal : 5 motor + lokasi GPS contoh (area Jakarta)
   ===================================================================== */

USE master;
GO

IF DB_ID(N'RentalMotorKito') IS NULL
    CREATE DATABASE RentalMotorKito;
GO

USE RentalMotorKito;
GO

/* ---------------------------------------------------------------------
   TABEL: motor
   --------------------------------------------------------------------- */
IF OBJECT_ID(N'dbo.motor', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.motor (
        id          INT IDENTITY(1,1) NOT NULL CONSTRAINT PK_motor PRIMARY KEY,
        nama        NVARCHAR(100)  NOT NULL,
        plat        NVARCHAR(20)   NOT NULL CONSTRAINT UQ_motor_plat UNIQUE,
        tahun       INT            NOT NULL,
        harga_sewa  DECIMAL(18,2)  NOT NULL CONSTRAINT DF_motor_harga DEFAULT 0,
        status      NVARCHAR(20)   NOT NULL CONSTRAINT DF_motor_status DEFAULT N'Tersedia',
        gambar      VARBINARY(MAX) NULL,
        CONSTRAINT CK_motor_status CHECK (status IN (N'Tersedia', N'Disewa'))
    );
END
GO

-- Database lama: tambah kolom foto motor bila belum ada (aman dijalankan berulang)
IF COL_LENGTH(N'dbo.motor', N'gambar') IS NULL
    ALTER TABLE dbo.motor ADD gambar VARBINARY(MAX) NULL;
GO

/* ---------------------------------------------------------------------
   TABEL: penyewaan
   --------------------------------------------------------------------- */
IF OBJECT_ID(N'dbo.penyewaan', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.penyewaan (
        id                   INT IDENTITY(1,1) NOT NULL CONSTRAINT PK_penyewaan PRIMARY KEY,
        no_transaksi         NVARCHAR(30)   NOT NULL CONSTRAINT UQ_penyewaan_notrx UNIQUE,
        motor_id             INT            NOT NULL,
        penyewa              NVARCHAR(100)  NOT NULL,
        no_hp                NVARCHAR(20)   NOT NULL,
        alamat               NVARCHAR(255)  NULL,
        tgl_sewa             DATETIME2(0)   NOT NULL,
        tgl_kembali_rencana  DATETIME2(0)   NOT NULL,
        tgl_kembali_aktual   DATETIME2(0)   NULL,
        durasi               INT            NOT NULL,
        satuan               NVARCHAR(10)   NOT NULL,
        biaya_sewa           DECIMAL(18,2)  NOT NULL,
        denda                DECIMAL(18,2)  NOT NULL CONSTRAINT DF_penyewaan_denda DEFAULT 0,
        total                DECIMAL(18,2)  NOT NULL,
        pembayaran           DECIMAL(18,2)  NOT NULL CONSTRAINT DF_penyewaan_bayar DEFAULT 0,
        status               NVARCHAR(20)   NOT NULL CONSTRAINT DF_penyewaan_status DEFAULT N'Aktif',
        nik                  NVARCHAR(16)   NULL,
        no_sim               NVARCHAR(30)   NULL,
        jaminan              NVARCHAR(30)   NULL,
        CONSTRAINT FK_penyewaan_motor FOREIGN KEY (motor_id) REFERENCES dbo.motor(id),
        CONSTRAINT CK_penyewaan_status CHECK (status IN (N'Aktif', N'Selesai'))
    );

    CREATE INDEX IX_penyewaan_tgl_sewa ON dbo.penyewaan (tgl_sewa);
    CREATE INDEX IX_penyewaan_status   ON dbo.penyewaan (status);
    CREATE INDEX IX_penyewaan_motor    ON dbo.penyewaan (motor_id);
END
GO

/* ---------------------------------------------------------------------
   TABEL: gps_lokasi  (posisi TERAKHIR tiap motor, 1 baris per motor)
   --------------------------------------------------------------------- */
IF OBJECT_ID(N'dbo.gps_lokasi', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.gps_lokasi (
        motor_id      INT           NOT NULL CONSTRAINT PK_gps_lokasi PRIMARY KEY,
        latitude      DECIMAL(9,6)  NOT NULL,
        longitude     DECIMAL(9,6)  NOT NULL,
        kecepatan     DECIMAL(5,1)  NOT NULL CONSTRAINT DF_gps_lokasi_kec DEFAULT 0,   -- km/jam
        waktu_update  DATETIME2(0)  NOT NULL CONSTRAINT DF_gps_lokasi_waktu DEFAULT SYSDATETIME(),
        CONSTRAINT FK_gps_lokasi_motor FOREIGN KEY (motor_id) REFERENCES dbo.motor(id) ON DELETE CASCADE,
        CONSTRAINT CK_gps_lokasi_lat CHECK (latitude  BETWEEN -90  AND 90),
        CONSTRAINT CK_gps_lokasi_lon CHECK (longitude BETWEEN -180 AND 180)
    );
END
GO

/* ---------------------------------------------------------------------
   TABEL: gps_riwayat  (log semua titik posisi -> untuk menggambar rute)
   --------------------------------------------------------------------- */
IF OBJECT_ID(N'dbo.gps_riwayat', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.gps_riwayat (
        id         BIGINT IDENTITY(1,1) NOT NULL CONSTRAINT PK_gps_riwayat PRIMARY KEY,
        motor_id   INT           NOT NULL,
        latitude   DECIMAL(9,6)  NOT NULL,
        longitude  DECIMAL(9,6)  NOT NULL,
        kecepatan  DECIMAL(5,1)  NOT NULL CONSTRAINT DF_gps_riwayat_kec DEFAULT 0,
        waktu      DATETIME2(0)  NOT NULL CONSTRAINT DF_gps_riwayat_waktu DEFAULT SYSDATETIME(),
        CONSTRAINT FK_gps_riwayat_motor FOREIGN KEY (motor_id) REFERENCES dbo.motor(id) ON DELETE CASCADE
    );

    CREATE INDEX IX_gps_riwayat_motor_waktu ON dbo.gps_riwayat (motor_id, waktu DESC);
END
GO

/* ---------------------------------------------------------------------
   STORED PROCEDURE: sp_UpdateLokasiGPS
   Dipanggil aplikasi (menu Pelacakan GPS) dan bisa juga dipanggil oleh
   alat/server GPS tracker:
       EXEC dbo.sp_UpdateLokasiGPS @motor_id = 1, @latitude = -6.2, @longitude = 106.8, @kecepatan = 25;
   --------------------------------------------------------------------- */
CREATE OR ALTER PROCEDURE dbo.sp_UpdateLokasiGPS
    @motor_id   INT,
    @latitude   DECIMAL(9,6),
    @longitude  DECIMAL(9,6),
    @kecepatan  DECIMAL(5,1) = 0
AS
BEGIN
    SET NOCOUNT ON;

    IF NOT EXISTS (SELECT 1 FROM dbo.motor WHERE id = @motor_id)
    BEGIN
        RAISERROR(N'Motor dengan id %d tidak ditemukan.', 16, 1, @motor_id);
        RETURN;
    END

    DECLARE @now DATETIME2(0) = SYSDATETIME();

    BEGIN TRY
        BEGIN TRAN;

        UPDATE dbo.gps_lokasi
           SET latitude = @latitude, longitude = @longitude,
               kecepatan = @kecepatan, waktu_update = @now
         WHERE motor_id = @motor_id;

        IF @@ROWCOUNT = 0
            INSERT INTO dbo.gps_lokasi (motor_id, latitude, longitude, kecepatan, waktu_update)
            VALUES (@motor_id, @latitude, @longitude, @kecepatan, @now);

        INSERT INTO dbo.gps_riwayat (motor_id, latitude, longitude, kecepatan, waktu)
        VALUES (@motor_id, @latitude, @longitude, @kecepatan, @now);

        COMMIT;
    END TRY
    BEGIN CATCH
        IF @@TRANCOUNT > 0 ROLLBACK;
        THROW;
    END CATCH
END
GO

/* ---------------------------------------------------------------------
   VIEW (opsional, memudahkan query manual di SSMS)
   --------------------------------------------------------------------- */
CREATE OR ALTER VIEW dbo.vw_PenyewaanDetail
AS
SELECT p.id, p.no_transaksi, p.penyewa, p.no_hp, p.nik, p.no_sim, p.jaminan,
       m.nama AS motor, m.plat,
       p.tgl_sewa, p.tgl_kembali_rencana, p.tgl_kembali_aktual,
       p.durasi, p.satuan, p.biaya_sewa, p.denda, p.total, p.pembayaran, p.status
FROM dbo.penyewaan p
JOIN dbo.motor m ON m.id = p.motor_id;
GO

CREATE OR ALTER VIEW dbo.vw_LaporanBulanan
AS
SELECT YEAR(tgl_sewa)  AS tahun,
       MONTH(tgl_sewa) AS bulan,
       COUNT(*)        AS jumlah_transaksi,
       SUM(biaya_sewa) AS total_pendapatan,
       SUM(denda)      AS total_denda
FROM dbo.penyewaan
GROUP BY YEAR(tgl_sewa), MONTH(tgl_sewa);
GO

/* ---------------------------------------------------------------------
   DATA AWAL (hanya diisi jika tabel masih kosong)
   --------------------------------------------------------------------- */
IF NOT EXISTS (SELECT 1 FROM dbo.motor)
BEGIN
    INSERT INTO dbo.motor (nama, plat, tahun, harga_sewa, status) VALUES
        (N'Honda Beat',    N'B 1234 XY', 2022, 60000, N'Tersedia'),
        (N'Yamaha NMAX',   N'B 5678 AB', 2023, 90000, N'Tersedia'),
        (N'Honda Vario',   N'B 9012 CD', 2021, 75000, N'Tersedia'),
        (N'Yamaha Aerox',  N'B 3456 EF', 2023, 95000, N'Tersedia'),
        (N'Suzuki Satria', N'B 7890 GH', 2020, 70000, N'Tersedia');
END
GO

-- Lokasi GPS contoh (Monas, Bundaran HI, Blok M, Kota Tua, Senayan)
IF NOT EXISTS (SELECT 1 FROM dbo.gps_lokasi)
BEGIN
    INSERT INTO dbo.gps_lokasi (motor_id, latitude, longitude, kecepatan)
    SELECT m.id, v.lat, v.lon, 0
    FROM dbo.motor m
    JOIN (VALUES (N'B 1234 XY', -6.175400, 106.827200),
                 (N'B 5678 AB', -6.195100, 106.823000),
                 (N'B 9012 CD', -6.244200, 106.799300),
                 (N'B 3456 EF', -6.135200, 106.813300),
                 (N'B 7890 GH', -6.218500, 106.802300)) v(plat, lat, lon)
      ON v.plat = m.plat;

    -- 5 titik riwayat per motor (mundur tiap 5 menit) supaya rute langsung terlihat
    INSERT INTO dbo.gps_riwayat (motor_id, latitude, longitude, kecepatan, waktu)
    SELECT l.motor_id,
           l.latitude  - n.k * 0.0008,
           l.longitude - n.k * 0.0006,
           CASE WHEN n.k = 0 THEN 0 ELSE 20 + n.k * 3 END,
           DATEADD(MINUTE, -n.k * 5, SYSDATETIME())
    FROM dbo.gps_lokasi l
    CROSS JOIN (VALUES (0), (1), (2), (3), (4)) n(k);
END
GO

PRINT N'Database RentalMotorKito siap dipakai.';
GO

/* ---------------------------------------------------------------------
   TABEL: admin  (fitur tambahan: login). Aplikasi juga membuatnya otomatis.
   Akun bawaan dibuat oleh aplikasi: admin / admin123
   --------------------------------------------------------------------- */
IF OBJECT_ID(N'dbo.admin', N'U') IS NULL
    CREATE TABLE dbo.admin (
        id            INT IDENTITY(1,1) NOT NULL PRIMARY KEY,
        username      NVARCHAR(50)  NOT NULL UNIQUE,
        password_hash NVARCHAR(64)  NOT NULL,
        nama          NVARCHAR(100) NULL
    );
GO
