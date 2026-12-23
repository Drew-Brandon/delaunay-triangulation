extends Resource
class_name SaveConfig

@export
var save_file_name: String = "save_data"

@export
var save_file_tag: String = "save"

func get_save_path() -> String:
	return "user://{0}.{1}".format([save_file_name, save_file_tag])

func print_open_error(save_file_path: String):
	printerr("Error opening save file ({0}): {1}".format([
		save_file_path,
		error_string(FileAccess.get_open_error())
	]))

func save_data(data):
	var save_file_path: String = get_save_path()
	var save_file: FileAccess = FileAccess.open(save_file_path, FileAccess.WRITE)
	
	if save_file == null:
		print_open_error(save_file_path)
		return null
	
	save_file.store_var(data)

func load_data():
	var save_file_path: String = get_save_path()
	var save_file: FileAccess = FileAccess.open(save_file_path, FileAccess.READ)
	
	if save_file == null:
		print_open_error(save_file_path)
		return null
	
	return save_file.get_var()
