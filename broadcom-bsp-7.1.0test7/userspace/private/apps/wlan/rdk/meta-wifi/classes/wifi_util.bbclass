def check_feature(d, file, feature):
    impl_dir = d.getVar('WLIMPL_PATH')
    search_file = os.path.join(impl_dir, file)
    try:
        bb.note(search_file)
        with open(search_file, 'r') as file:
            for line in file:
                if feature in line and not line.strip().startswith("#"):
                    return feature 
        return ""
    except FileNotFoundError:
        bb.note(f"Error: The file at '{search_file}' was not found.")
        return ""
    except Exception as e:
        return ""


# Return the relative subdirectory under base_dir that contains a file whose
# name starts with prefix, or empty string if not found.
brcm_find_file() {
    local base_dir=$1
    local prefix=$2
    local found dir
    found=$(find "$base_dir" -name "$prefix*" 2>/dev/null | head -1)
    [ -z "$found" ] && echo "" && return
    dir=$(dirname "$found")
    if [ "$dir" = "$base_dir" ]; then
        echo "."
    else
        echo "$dir" | sed "s|^$base_dir/||"
    fi
}
