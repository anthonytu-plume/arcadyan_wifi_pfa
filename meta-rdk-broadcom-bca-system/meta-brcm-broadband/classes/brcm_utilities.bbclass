# python APIs with namespace brcm_utilities.xxxxx
# 1. brcm_utilities.get_SRC_URI_reps(d, basedir, list of execuded dirs, append_str)
python __anonymous() {
    class BRCM_UTILITIES:
        @staticmethod
        def get_required_files(d, base_dir, excluded_dirs=None, relative_base=None):
            import os
            base_dir = os.path.abspath(base_dir)
            if excluded_dirs is None:
                excluded_dirs = []

            excluded_paths = set(os.path.abspath(os.path.join(base_dir, e)) for e in excluded_dirs)
            result = []

            def is_excluded(path):
                return any(path == ex or path.startswith(ex + os.sep) for ex in excluded_paths)

            def should_include_as_dir(dir_path):
                for root, dirs, files in os.walk(dir_path):
                    abs_root = os.path.abspath(root)
                    if is_excluded(abs_root):
                        return False
                    for d in dirs:
                        if is_excluded(os.path.join(abs_root, d)):
                            return False
                    for f in files:
                        if is_excluded(os.path.join(abs_root, f)):
                            return False
                return True

            def collect(path):
                abs_path = os.path.abspath(path)
                if is_excluded(abs_path):
                    return

                if os.path.isfile(abs_path):
                    result.append(abs_path)
                    return

                if should_include_as_dir(abs_path):
                    result.append(abs_path)
                else:
                    for entry in os.listdir(abs_path):
                        entry_path = os.path.join(abs_path, entry)
                        collect(entry_path)

            collect(base_dir)


            if relative_base is None:
                return sorted(result)
            else:
                return sorted([os.path.relpath(p, relative_base) for p in result])

        @staticmethod
        def get_SRC_URI_reps(d, base_dir, excluded=None, append_str=None):
            import os
            bcasdk_root=d.getVar("BCASDK_ROOT")
            excluded_dirs=[ bcasdk_root+d for d in excluded ]
            files_list = BRCM_UTILITIES.get_required_files(d, bcasdk_root+base_dir, excluded_dirs, bcasdk_root)
            if append_str is  None:
                result = [ "file://"+p for p in files_list ]
            else:
                result = [ "file://"+p+append_str for p in files_list ]

            return " ".join(result)

        @staticmethod
        def append_SRC_URI(d, base_dir, excluded=None, append_str=";subdir=source"):
            current_src_uri = d.getVar('SRC_URI', True) or ""
            append_src_uri = brcm_utilities.get_SRC_URI_reps(d, base_dir, excluded, append_str)
            #bb.warn(append_src_uri)
            d.setVar('SRC_URI', f"{current_src_uri} {append_src_uri}")

        @staticmethod
        def get_SRC_URI_from_cfg(infile, fetcher_str="file://", append_str=";subdir=source"):
            with open(infile, "r") as fin:
                lines = [fetcher_str+line.strip()+append_str for line in fin if line.strip() and not line.strip().startswith("//")]
            return " ".join(lines)

        @staticmethod
        def get_SRC_URI_from_cfg_validate(infile, fetcher_str="file://", append_str=";subdir=source", validate_paths=True):
            """
            Generate SRC_URI from config file with optional path validation.
            If validate_paths=True, only include paths that exist in FILESEXTRAPATHS.
            """
            import os
            valid_lines = []
            skipped_paths = []
            
            # Get base search paths from FILESEXTRAPATHS
            filesextrapaths = d.getVar('FILESEXTRAPATHS', True) or ""
            search_paths = [p.strip() for p in filesextrapaths.split(':') if p.strip()]
            
            with open(infile, "r") as fin:
                for line in fin:
                    line = line.strip()
                    # Skip empty lines and comments
                    if not line or line.startswith("//"):
                        continue
                    
                    # If validation is disabled, add all non-comment lines
                    if not validate_paths:
                        valid_lines.append(fetcher_str + line + append_str)
                        continue
                    
                    # Check if the path exists in any of the search paths
                    path_exists = False
                    for search_path in search_paths:
                        full_path = os.path.join(search_path, line)
                        if os.path.exists(full_path):
                            path_exists = True
                            break
                    
                    if path_exists:
                        valid_lines.append(fetcher_str + line + append_str)
                    else:
                        skipped_paths.append(line)
            
            # Warn about skipped paths
            if skipped_paths:
                bb.warn("bcm-userspace: Skipping missing sources from config file:")
                for path in skipped_paths:
                    bb.warn(f"  - {path}")
            
            return " ".join(valid_lines)

        @staticmethod
        def generate_SRC_URI(infile, fetcher_str="file://", append_str=";subdir=source"):
            current_src_uri = d.getVar('SRC_URI', True) or ""
            append_src_uri=brcm_utilities.get_SRC_URI_from_cfg(infile, fetcher_str, append_str)
            d.setVar('SRC_URI', f"{current_src_uri} {append_src_uri}")

        @staticmethod
        def generate_SRC_URI_validate(infile, fetcher_str="file://", append_str=";subdir=source", validate_paths=True):
            """
            Generate SRC_URI from config file with optional path validation.
            Use this instead of generate_SRC_URI to skip missing paths instead of failing.
            """
            current_src_uri = d.getVar('SRC_URI', True) or ""
            append_src_uri=brcm_utilities.get_SRC_URI_from_cfg_validate(infile, fetcher_str, append_str, validate_paths)
            d.setVar('SRC_URI', f"{current_src_uri} {append_src_uri}")


    import builtins
    builtins.brcm_utilities = BRCM_UTILITIES
}

# install file or directory, ignore none existing
brcm_install() {
    #example:
    #brcm_install "source/source.sh" "dest"
    #same as
    #brcm_install "source/source.sh" "dest/source.sh"
    #brcm_install "source" "dest" '*.sh'
    #brcm_install "source" "dest" '*'
    #when copy and rename
    #brcm_install "source" "dest" "source.sh" "dest.sh"
    local source_dir="$1"
    local dest_dir="$2"
    local source_filename="$3"
    local dest_filename=""
    echo "souce_dir:${source_dir}"
    echo "dest_dir:${dest_dir}"

    if [[ -z $3 ]]; then
        source_filename=$(basename $source_dir)
        source_dir=$(dirname $source_dir)
    fi
    if [[ -n $4 ]]; then
        dest_filename="$4"
    fi

    if [[ -d $source_dir ]]; then
        echo "ls $source_dir :$source_filename 2>/dev/null"
        files=$(ls $source_dir/$source_filename || echo "")
        if [[ -n $files ]]; then
            dest_dir="${dest_dir%%${source_filename}}"
            if [[ ! -d $dest_dir ]]; then
                echo "mkdir :$dest_dir"
                mkdir -p  $dest_dir
            else
                echo "$dest_dir: does exits"
                ls -la $dest_dir
            fi
            cp -av --no-preserve=ownership $source_dir/$source_filename $dest_dir/$dest_filename
        else
            echo "could not find file:$source_filename under $source_dir"
        fi
    else
        echo "$source_dir does not exist"
    fi
}

