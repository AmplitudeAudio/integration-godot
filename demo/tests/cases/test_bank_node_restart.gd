extends RefCounted

var reason := ""


func run(tree) -> bool:
	if Amplitude.start() != OK:
		reason = "start() failed"
		return false
	var bank := AmplitudeBank.new()
	bank.bank_path = "init.ambank"
	bank.load_on_ready = true
	tree.root.add_child(bank)
	await tree.process_frame
	Amplitude.stop()
	if Amplitude.start() != OK:
		reason = "restart failed"
		return false
	for i in 5:
		await tree.process_frame
	bank.free()
	for i in 3:
		await tree.process_frame
	if not Amplitude.is_bank_loaded("init.ambank"):
		reason = "init.ambank released by the node after a restart (over-release)"
		return false
	return true
