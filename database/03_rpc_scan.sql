-- AgriTrack RFID: Server-Side Scan Validation, FEFO Alerting & Audit Logging

CREATE OR REPLACE FUNCTION process_rfid_scan(
  p_rfid_uid     TEXT,
  p_event_type   TEXT DEFAULT 'CHECK',
  p_temp_c       NUMERIC DEFAULT NULL,
  p_humidity_pct NUMERIC DEFAULT NULL,
  p_scanned_at   TIMESTAMPTZ DEFAULT NOW()
)
RETURNS JSONB
LANGUAGE plpgsql
SECURITY DEFINER
AS $$
DECLARE
  v_batch          batches%ROWTYPE;
  v_crop_name      TEXT;
  v_days_remaining INTEGER;
  v_alert_level    TEXT;
  v_new_status     TEXT;
BEGIN
  SELECT * INTO v_batch
  FROM batches
  WHERE UPPER(rfid_uid) = UPPER(TRIM(p_rfid_uid));

  IF NOT FOUND THEN
    RETURN jsonb_build_object(
      'error', 'RFID tag not registered: ' || UPPER(TRIM(p_rfid_uid))
    );
  END IF;

  SELECT name INTO v_crop_name
  FROM crops
  WHERE crop_code = v_batch.crop_code;

  v_days_remaining := CEIL(EXTRACT(EPOCH FROM (v_batch.expiry_date - p_scanned_at)) / 86400.0)::INTEGER;

  IF v_days_remaining <= 0 THEN
    v_alert_level := 'EXPIRED';
  ELSIF v_days_remaining <= 3 THEN
    v_alert_level := 'WARNING';
  ELSE
    v_alert_level := 'FRESH';
  END IF;

  v_new_status := v_batch.status;
  IF UPPER(p_event_type) = 'DISPATCH' THEN
    v_new_status := 'DISPATCHED';
  ELSIF v_days_remaining <= 0 AND v_batch.status = 'IN_STORAGE' THEN
    v_new_status := 'EXPIRED';
  END IF;

  IF v_new_status IS DISTINCT FROM v_batch.status THEN
    UPDATE batches
    SET status = v_new_status
    WHERE batch_id = v_batch.batch_id;
  END IF;

  INSERT INTO scan_logs (batch_id, event_type, temp_c, humidity_pct, scanned_at)
  VALUES (v_batch.batch_id, UPPER(p_event_type), p_temp_c, p_humidity_pct, p_scanned_at);

  RETURN jsonb_build_object(
    'batch_id',       v_batch.batch_id,
    'rfid_uid',       v_batch.rfid_uid,
    'crop',           COALESCE(v_crop_name, v_batch.crop_code),
    'days_remaining', v_days_remaining,
    'alert_level',    v_alert_level,
    'status',         v_new_status,
    'event_type',     UPPER(p_event_type),
    'expiry_date',    v_batch.expiry_date
  );
END;
$$;
