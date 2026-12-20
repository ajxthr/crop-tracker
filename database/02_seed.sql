-- AgriTrack RFID: Sample Crops & Test Batches

INSERT INTO crops (crop_code, name, default_shelf_days, ideal_temp_c) VALUES
  ('TOM-01', 'Roma Tomatoes',     10, 12.0),
  ('SPN-01', 'Baby Spinach',       7,  2.0),
  ('STR-01', 'Strawberries',       5,  1.5),
  ('POT-01', 'Russet Potatoes',   60,  8.0),
  ('MNG-01', 'Alphonso Mangoes',  12, 13.0)
ON CONFLICT (crop_code) DO NOTHING;

INSERT INTO batches (batch_id, rfid_uid, crop_code, field_plot, weight_kg, harvest_date, expiry_date, status) VALUES
  ('B204', 'A1:B2:C3:D4', 'TOM-01', 'Plot A-1', 24.5, NOW() - INTERVAL '2 days',  NOW() + INTERVAL '8 days',  'IN_STORAGE'),
  ('B205', 'B5:C6:D7:E8', 'SPN-01', 'Plot B-3', 12.0, NOW() - INTERVAL '5 days',  NOW() + INTERVAL '2 days',  'IN_STORAGE'),
  ('B206', 'C9:D0:E1:F2', 'STR-01', 'Plot C-2',  8.0, NOW() - INTERVAL '6 days',  NOW() - INTERVAL '1 day',   'EXPIRED'),
  ('B207', 'D3:E4:F5:A6', 'MNG-01', 'Plot A-4', 30.0, NOW() - INTERVAL '1 day',   NOW() + INTERVAL '11 days', 'IN_STORAGE')
ON CONFLICT (batch_id) DO NOTHING;
