extends RefCounted

var reason := ""
var skipped := false


func run(tree) -> bool:
	var base := ProjectSettings.globalize_path("user://index_cycle_test")
	# Short names: Windows stops at 260 characters, which would come before the limit of 32 levels.
	var sounds := base.path_join("s")
	var link := sounds.path_join("l")
	DirAccess.make_dir_recursive_absolute(sounds)
	var access := DirAccess.open(base)
	if access == null or access.create_link(base, link) != OK:
		skipped = true
		DirAccess.remove_absolute(sounds)
		DirAccess.remove_absolute(base)
		return true

	var index := AmplitudeProjectIndex.new()
	var result := index.load(base)
	var errors := index.get_errors()
	DirAccess.remove_absolute(link)
	DirAccess.remove_absolute(sounds)
	DirAccess.remove_absolute(base)

	if result != OK:
		reason = "load of a symlink cycle returned %d" % result
		return false
	if errors.size() != 1 or not errors[0].contains("folder nesting deeper than 32 levels skipped"):
		reason = "expected exactly one nesting error, got %s" % [errors]
		return false
	return true
