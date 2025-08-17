-- Proposed DB schema

create table alert_config_server (
	-- Used to track schema updates
	version integer not null
);

create table snapshots (
	-- ULID, which is both an ID and a millisecond mostly-monotonic timestamp
	id text primary key,
	-- The id of the last full snapshot if this snapshot is a delta,
	-- or null if this is a snapshot.
	parent_snapshot text,
	-- Foreign key
	machine_id text,
	server_instance text
);

create table config_keys (
	id integer primary key autoincrement,
	k text not null
);

create table key_value_pairs (
	-- Foreign key on snapshots
	snapshot text not null,
	-- Foreign key on config_keys table - The keys might be long, so we 
	-- should de-dupe them.
	k text,
	-- Values are not de-duped, it's easy enough to store them directly
	v text not null
);

-- Putting a full snapshot into the DB
-- A delta snapshot is the same except that the parent_snapshot
-- is the ID of the last full snapshot, 
-- and the config_keys and key_value_pairs insert statements
-- don't cover unchanged values.

begin transaction;

insert into snapshots (id, parent_snapshot, machine_id, server_instance)
values (?, null, ?, ?);

insert into config_keys (k)
values ("status/serial_number"),
values ("status/aw_monotonic"),
values ("status/kernel_uptime");

insert into key_value_pairs (snapshot, k, v)
values (?, select id from config_keys where k == "status/serial_number", ?),
values (?, select id from config_keys where k == "status/aw_monotonic", ?),
values (?, select id from config_keys where k == "status/kernel_uptime", ?);

commit;

-- Garbage collecting old snapshots

begin transaction;

-- Most of the disk space will be used here.
delete from key_value_pairs where snapshot < ?;

-- We could also delete these, but on a longer interval.
delete from snapshots where id < ?;

commit;

-- Find last time the sensor was reporting to us but not monitoring.
-- (Probably calibrating. This won't catch power outages.)

select snapshot from key_value_pairs join snapshots
on key_value_pairs.snapshot == snapshots.id 
where snapshots.machine_id == ?
and k == "status/aw_monitoring_calibration" 
and v != "monitoring"
order by snapshot desc
limit 1;
