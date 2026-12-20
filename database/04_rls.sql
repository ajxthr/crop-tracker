-- AgriTrack RFID: Row Level Security (RLS) Policies

ALTER TABLE crops ENABLE ROW LEVEL SECURITY;
ALTER TABLE batches ENABLE ROW LEVEL SECURITY;
ALTER TABLE scan_logs ENABLE ROW LEVEL SECURITY;

-- Public read-only access for dashboard viewing
CREATE POLICY "Public read crops" ON crops FOR SELECT USING (true);
CREATE POLICY "Public read batches" ON batches FOR SELECT USING (true);
CREATE POLICY "Public read scan_logs" ON scan_logs FOR SELECT USING (true);

-- Authenticated write access only (requires Supabase Auth login)
CREATE POLICY "Auth write crops" ON crops
  FOR ALL TO authenticated USING (true) WITH CHECK (true);

CREATE POLICY "Auth write batches" ON batches
  FOR ALL TO authenticated USING (true) WITH CHECK (true);

CREATE POLICY "Auth write scan_logs" ON scan_logs
  FOR ALL TO authenticated USING (true) WITH CHECK (true);
