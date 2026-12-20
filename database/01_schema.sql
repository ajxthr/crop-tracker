-- AgriTrack RFID: Core Database Schema

CREATE TABLE IF NOT EXISTS crops (
  crop_code          TEXT PRIMARY KEY,
  name               TEXT NOT NULL,
  default_shelf_days INTEGER NOT NULL CHECK (default_shelf_days > 0),
  ideal_temp_c       NUMERIC(4,1)
);

CREATE TABLE IF NOT EXISTS batches (
  batch_id     TEXT PRIMARY KEY,
  rfid_uid     TEXT NOT NULL UNIQUE,
  crop_code    TEXT NOT NULL REFERENCES crops(crop_code) ON UPDATE CASCADE,
  field_plot   TEXT,
  weight_kg    NUMERIC(8,2) CHECK (weight_kg >= 0),
  harvest_date TIMESTAMPTZ NOT NULL,
  expiry_date  TIMESTAMPTZ NOT NULL,
  status       TEXT NOT NULL DEFAULT 'IN_STORAGE'
               CHECK (status IN ('IN_STORAGE', 'DISPATCHED', 'EXPIRED', 'QUARANTINED'))
);

CREATE TABLE IF NOT EXISTS scan_logs (
  id           BIGSERIAL PRIMARY KEY,
  batch_id     TEXT NOT NULL REFERENCES batches(batch_id) ON DELETE CASCADE,
  event_type   TEXT NOT NULL CHECK (event_type IN ('INTAKE', 'CHECK', 'DISPATCH')),
  temp_c       NUMERIC(4,1),
  humidity_pct NUMERIC(4,1),
  scanned_at   TIMESTAMPTZ NOT NULL DEFAULT NOW()
);

-- Indexes for fast FEFO sorting and RFID lookups
CREATE INDEX IF NOT EXISTS idx_batches_expiry_date ON batches(expiry_date ASC);
CREATE INDEX IF NOT EXISTS idx_batches_rfid_uid    ON batches(rfid_uid);
CREATE INDEX IF NOT EXISTS idx_scan_logs_batch_id  ON scan_logs(batch_id);
CREATE INDEX IF NOT EXISTS idx_scan_logs_scanned_at ON scan_logs(scanned_at DESC);
