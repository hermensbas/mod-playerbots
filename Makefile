# Short commands to install and run a server with bots on Linux (Ubuntu 24.04 or later).
# Type `make` to see them all. The README explains the steps, and your choices are in Makefile.env.
#
# This file has to stay in <core>/modules/mod-playerbots: that is how it finds the core.

MODULE := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
CORE   := $(realpath $(abspath $(MODULE)/../..))
BUILD  := $(CORE)/var/build
DIST   := $(CORE)/env/dist
BIN    := $(DIST)/bin
ETC    := $(DIST)/etc

include $(MODULE)/Makefile.env

ifeq ($(strip $(REALM_IP)),)
    REALM_IP := $(firstword $(shell hostname -I))
endif
# All cores, but not more than one per GB of memory: the compiler needs up to 0.8 GB for each.
ifeq ($(strip $(CPU_CORE_COUNT)),)
    CPU_CORE_COUNT := $(shell awk -v cores="$$(nproc)" '/^MemTotal/ { use = int($$2 / 1000000); \
                if (use > cores) use = cores; print (use < 1) ? 1 : use }' /proc/meminfo)
endif
# The name as a text in SQL: Bob's server
QUOTE    := '
SQL_NAME := $(subst $(QUOTE),$(QUOTE)$(QUOTE),$(subst ",,$(REALM_NAME)))

SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.NOTPARALLEL:
.DEFAULT_GOAL := help
.PHONY: help download deps install database build build-debug download-map playerbot-map client-map node-images \
        config start start-debug console stop backup restore check format check-warnings check-folder check-core \
        check-programs check-built check-client check-stopped

# What `make backup` copies: the accounts, the characters, and what the bots remember.
BACKUP_DATABASES := acore_auth acore_characters acore_playerbots

define HELP

  INSTALL a new server, in this order. Your settings are in Makefile.env
    1. make download              download the core, and the newest version of the bots
    2. make deps                  install the programs that are needed (Ubuntu)
    3. make install               these four steps in one go:
         - make database          make the database user and the databases
         - make build             compile the core and the bots
         - make download-map      download the maps
         - make config            make the settings files
    4. make playerbot-map         make better walking maps for the bots, without a game client
    5. make start                 start the server

  EVERY DAY
    make start                    start the server
    make console                  look at the server. Leave it with Ctrl+B and then D
    make stop                     save everything and stop the server
    make backup                   copy your accounts, characters and bots
    make restore                  show your backups, and put one back

  UPDATE to the newest version
    make stop && make backup && make download && make build && make config && make start

  OPTIONAL
    make client-map               make all maps from your own game client (CLIENT_DATA in Makefile.env)
    make node-images              draw the travel nodes of the bots on a map of the world and of each dungeon

  FIND A CRASH
    make build-debug              compile a slow server that shows everything to the debugger
    make start-debug              start the server in the debugger (GDB)

  CHANGE THE CODE
    make check                    check the code standard. The rules: .agents/docs/cpp-playerbots.md
    make format                   repair the layout of the code
    make check-warnings           compile only the bots, with all warnings on. It installs nothing

endef

# Shell functions for the commands below.
define FUNCTIONS
die() { printf '\nSTOPPED: %s\n' "$$*" >&2; exit 1; }

# The process numbers of worldserver or authserver, only those of this folder.
pids() {
    local pid
    for pid in $$(pgrep -x "$$1"); do
        if [[ "$$(readlink "/proc/$$pid/exe")" == "$(BIN)/$$1"* ]]; then echo "$$pid"; fi
    done
}

# download <folder> <repository> <branch>: a new copy, or the newest version of the copy that is there.
# It never deletes something of yours: with own commits it stops, and own changes in the files stay.
# refs/installer/last is what it downloaded the last time. Without own commits after that, it can also follow a branch
# of which the history was replaced.
download() {
    if [ ! -e "$$1/.git" ]; then
        git init -q -b "$$3" "$$1"
        git -C "$$1" remote add origin "$$2"
    fi
    echo "Downloading $$2 ($$3)"
    git -C "$$1" fetch "$$2" "$$3" || die "could not download it. Look at the repository and branch in Makefile.env."
    if git -C "$$1" rev-parse -q --verify "refs/heads/$$3" > /dev/null; then
        git -C "$$1" checkout -q "$$3" || die "you have changes in $$1 that are in the way."
        if git -C "$$1" merge-base --is-ancestor HEAD FETCH_HEAD; then
            git -C "$$1" merge -q --ff-only --autostash FETCH_HEAD || die "you have changes in $$1 that are in the way."
        elif [ "$$(git -C "$$1" rev-parse HEAD)" = "$$(git -C "$$1" rev-parse -q --verify refs/installer/last)" ]; then
            git -C "$$1" reset -q --keep FETCH_HEAD || die "you have changes in $$1 that are in the way."
        else
            die "you have own commits in $$1. Use git there."
        fi
    else
        git -C "$$1" checkout -q -b "$$3" FETCH_HEAD || die "you have changes in $$1 that are in the way."
    fi
    git -C "$$1" update-ref refs/installer/last HEAD
    git -C "$$1" log -1 --format='  now: %h %cs %s'
}

# compile <folder> <cmake options>...
compile() {
    local folder="$(BUILD)/$$1"
    shift
    cmake -S "$(CORE)" -B "$$folder" -DCMAKE_INSTALL_PREFIX="$(DIST)" -DCMAKE_C_COMPILER=clang \
        -DCMAKE_CXX_COMPILER=clang++ -DSCRIPTS=static -DMODULES=static -DAPPS_BUILD=all -DTOOLS_BUILD=all "$$@" \
        || die "CMake gave an error, see above."
    printf '\nCompiling with %s cores. The first time takes long.\n\n' "$(CPU_CORE_COUNT)"
    cmake --build "$$folder" -j "$(CPU_CORE_COUNT)" \
        || die "the compile gave an error, see the first one above. 'Killed' = too little memory: set CPU_CORE_COUNT=2."
    cmake --install "$$folder" > "$$folder/install.log" || die "the install step gave an error, see above."
}

# start_servers <command of the worldserver>
start_servers() {
    local name second
    [ -f "$(ETC)/worldserver.conf" ] || die "the settings files are missing. Type first: make config"
    [ -d "$(BIN)/mmaps" ] || die "the maps are missing. Type first: make download-map"
    if grep -qs unfinished "$(BIN)/data-version"; then
        die "the maps are not complete. Type again: make playerbot-map, or make client-map"
    fi
    for name in auth world; do tmux kill-session -t "=bots-$$name" 2> /dev/null || true; done

    # The authserver goes first: at the first start it makes the database with the realm.
    tmux new-session -d -s bots-auth -c "$(BIN)" "'$(CORE)/acore.sh' run-authserver; exec bash"
    for second in {1..120}; do
        if ss -ltnp | grep "pid=$$(pids authserver)," > /dev/null; then break; fi
        [ "$$second" -lt 120 ] || die "the authserver does not start. Look why with: tmux attach -t bots-auth"
        sleep 1
    done
    MYSQL_PWD=acore mysql -h 127.0.0.1 -u acore acore_auth \
        -e "UPDATE realmlist SET name = '$(SQL_NAME)', address = '$(REALM_IP)' WHERE id = 1" \
        || die "could not set the name and the address of the realm."

    tmux new-session -d -s bots-world -c "$(BIN)" "$$1; exec bash"
    printf '\nThe server is starting. The first time takes several minutes.\n'
    printf 'Look at it with:                  make console\n'
    printf 'Line for realmlist.wtf:           set realmlist %s\n' "$(REALM_IP)"
}
endef

help:
	@:$(info $(HELP))

# This folder is <core>/modules/mod-playerbots, and git leaves it alone in the core.
download: check-folder
	@$(FUNCTIONS)
	download "$(CORE)" "$(CORE_REPO)" "$(CORE_BRANCH)"
	download "$(MODULE)" "$(MODULE_REPO)" "$(MODULE_BRANCH)"
	printf '\nThe newest version is downloaded.\n'

deps: check-core
	@"$(CORE)/acore.sh" install-deps
	sudo service mysql start
	printf '\nThe programs are installed. Next: make install\n'

install: database build download-map config
	@printf '\nEverything is installed. Next: make start\n'

database: check-programs
	@$(FUNCTIONS)
	sudo mysql <<-'SQL' || die "MySQL gave an error, see above."
	CREATE USER IF NOT EXISTS 'acore'@'localhost' IDENTIFIED BY 'acore';
	CREATE USER IF NOT EXISTS 'acore'@'127.0.0.1' IDENTIFIED BY 'acore';
	GRANT ALL PRIVILEGES ON *.* TO 'acore'@'localhost';
	GRANT ALL PRIVILEGES ON *.* TO 'acore'@'127.0.0.1';
	CREATE DATABASE IF NOT EXISTS acore_auth DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
	CREATE DATABASE IF NOT EXISTS acore_characters DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
	CREATE DATABASE IF NOT EXISTS acore_world DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
	CREATE DATABASE IF NOT EXISTS acore_playerbots DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
	SQL
	printf '\nThe databases are made. The server fills them at the first start.\n'

build: check-core check-programs
	@$(FUNCTIONS)
	compile obj -DCMAKE_BUILD_TYPE=Release
	printf '\nThe server is compiled.\n'

# Without optimization, so that the debugger shows the value of every variable.
build-debug: check-core check-programs
	@$(FUNCTIONS)
	compile debug -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_C_FLAGS_RELWITHDEBINFO="-O0 -g -DNDEBUG" \
	    -DCMAKE_CXX_FLAGS_RELWITHDEBINFO="-O0 -g -DNDEBUG"
	printf '\nThe debug server is compiled. It is slow, so use fewer bots. Next: make start-debug\n'
	printf 'Back to the fast server: make build\n'

# The same script runs before each push (.githooks/pre-push).
check: check-folder
	@cd "$(MODULE)" && python3 apps/codestyle/check.py

format: check-folder
	@cd "$(MODULE)" && python3 apps/codestyle/check.py --format

# In a folder of its own and without an install: the server stays as it is.
check-warnings: check-core check-programs
	@$(FUNCTIONS)
	cmake -S "$(CORE)" -B "$(BUILD)/warnings" -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DSCRIPTS=none \
	    -DMODULES=static -DAPPS_BUILD=all -DTOOLS_BUILD=none -DCMAKE_BUILD_TYPE=Release -DWITH_WARNINGS=1 \
	    -DCMAKE_CXX_FLAGS="-Wall -Wextra -Werror" || die "CMake gave an error, see above."
	cmake --build "$(BUILD)/warnings" -j "$(CPU_CORE_COUNT)" --target modules \
	    || die "there are warnings, see the first one above."
	printf '\nNo warnings.\n'

download-map: check-core check-stopped
	@$(FUNCTIONS)
	"$(CORE)/acore.sh" client-data
	[ -d "$(BIN)/mmaps" ] || die "the download failed. Try it again: make download-map"
	printf '\nThe maps are ready.\n'

playerbot-map: check-built check-stopped
	@$(FUNCTIONS)
	[ -d "$(BIN)/vmaps" ] || die "the maps are missing. Type first: make download-map"
	TOOLS_DIR="$(BIN)" MMAP_THREADS="$(CPU_CORE_COUNT)" EXTRACT_DBC_AND_MAPS=false EXTRACT_VMAPS=false \
	    bash "$(MODULE)/tools/client_map_extractor/extract_client_maps.sh"

client-map: check-built check-client check-stopped
	@TOOLS_DIR="$(BIN)" MMAP_THREADS="$(CPU_CORE_COUNT)" WOW_CLIENT_DATA="$(CLIENT_DATA)" \
	    bash "$(MODULE)/tools/client_map_extractor/extract_client_maps.sh"

# The nodes that your server has now, in a new folder in travelnodes with the date and the time.
node-images: check-client
	@$(FUNCTIONS)
	[ -f "$(ETC)/modules/playerbots.conf" ] || die "the settings files are missing. Type first: make config"
	python3 -c "import PIL" 2> /dev/null || die "a program is missing. Type first: sudo apt install -y python3-pil"
	logs=$$(sed -n 's/^LogsDir *= *"\(.*\)".*/\1/p' "$(ETC)/worldserver.conf")
	python3 "$(MODULE)/tools/node_routes_image_generator/draw.py" --client "$(CLIENT_DATA)" \
	    --conf "$(ETC)/modules/playerbots.conf" --log "$${logs:-$(BIN)}/Playerbots.log"

# Makes the settings files that are missing. The lines of conf/worldserver.conf go into a new one only: what somebody
# changed later stays.
config: check-built
	@cd "$(ETC)"
	for file in authserver.conf modules/playerbots.conf; do
	    if [ ! -f "$$file" ]; then cp "$$file.dist" "$$file"; fi
	done
	if [ ! -f worldserver.conf ]; then
	awk '
	    { sub(/\r$$/, ""); name = "" }
	    /^[ \t]*[^#\[ \t]/ && index($$0, "=") {
	        name = substr($$0, 1, index($$0, "=") - 1)
	        gsub(/^[ \t]+|[ \t]+$$/, "", name)
	    }
	    FNR == NR { if (name != "") { line[name] = $$0; order[++count] = name }; next }
	    name in line { print line[name]; used[name] = 1; next }
	    { print }
	    END { for (i = 1; i <= count; ++i) if (!(order[i] in used)) print line[order[i]] }
	' "$(MODULE)/conf/worldserver.conf" worldserver.conf.dist > worldserver.conf.new
	mv worldserver.conf.new worldserver.conf
	fi
	printf '\nYour settings are in:\n    %s\n    %s\n' "$(ETC)/modules/playerbots.conf" "$(ETC)/worldserver.conf"

start: check-built check-stopped
	@$(FUNCTIONS)
	start_servers "'$(CORE)/acore.sh' run-worldserver"

start-debug: check-built check-stopped
	@$(FUNCTIONS)
	command -v gdb > /dev/null || die "GDB is missing. Type: make deps"
	readelf -S --wide "$(BIN)/worldserver" | grep '\.debug_info' > /dev/null \
	    || die "this is not a debug server. Type first: make build-debug"
	mkdir -p "$(DIST)/crashes"
	log="$(DIST)/crashes/worldserver_$$(date +%Y%m%d_%H%M%S).log"
	# GDB must not stop for these signals: they are the normal shutdown and a broken connection.
	cat > "$(BUILD)/worldserver.gdb" <<-GDB
	set logging file $$log
	set logging enabled on
	set debuginfod enabled on
	set pagination off
	set confirm off
	set print pretty on
	set print object on
	handle SIGTERM SIGCONT SIGPIPE nostop noprint pass
	run
	bt full
	thread apply all bt
	GDB
	start_servers "gdb -x '$(BUILD)/worldserver.gdb' ./worldserver"
	printf 'After a crash, all details are in: %s\n' "$$log"

console:
	@$(FUNCTIONS)
	tmux has-session -t "=bots-world" 2> /dev/null || die "the server does not run. Type: make start"
	TMUX= tmux attach -t "=bots-world"

stop:
	@$(FUNCTIONS)
	for name in world auth; do
	    pid="$$(pids "$${name}server")"
	    if [ -n "$$pid" ]; then
	        echo "Stopping the $${name}server..."
	        kill $$pid
	        # After a crash the server waits in GDB, and only stops when GDB lets it go on.
	        sleep 2
	        if grep -qs '^State:.t' "/proc/$${pid%%[^0-9]*}/status"; then
	            tmux send-keys -t "=bots-$$name:" continue C-m
	        fi
	        for second in {1..180}; do
	            if [ -z "$$(pids "$${name}server")" ]; then break; fi
	            sleep 1
	        done
	        [ -z "$$(pids "$${name}server")" ] || die "the $${name}server is still busy. Wait, and type again: make stop"
	    fi
	    tmux kill-session -t "=bots-$$name" 2> /dev/null || true
	done
	echo "The server is stopped."

# In var/backup of the core, a folder for each time. Nothing is ever deleted there.
backup:
	@$(FUNCTIONS)
	folder="$(CORE)/var/backup/$$(date +%Y%m%d_%H%M%S)"
	mkdir -p "$$folder"
	for name in $(BACKUP_DATABASES); do
	    MYSQL_PWD=acore mysqldump -h 127.0.0.1 -u acore --single-transaction --no-tablespaces --set-gtid-purged=OFF \
	        "$$name" | gzip > "$$folder/$$name.sql.gz" || die "the backup of $$name failed, see above."
	done
	du -h "$$folder"/*.gz
	printf '\nThe backup is made. Put it back with: make restore BACKUP=%s\n' "$$(basename "$$folder")"

# Without BACKUP it only shows the backups. Before it puts one back, it makes a new backup of what is there now. A
# database is made new and not only filled: the tables of a newer version would stop the updates at the next start.
restore:
	@$(FUNCTIONS)
	folder="$(CORE)/var/backup"
	if [ -z "$(BACKUP)" ]; then
	    [ -n "$$(ls "$$folder" 2> /dev/null)" ] || die "there is no backup yet. Type first: make backup"
	    printf 'Your backups, the newest is the last:\n\n'
	    ls "$$folder" | sed 's/^/    /'
	    printf '\nPut one back:  make stop && make restore BACKUP=%s\n' "$$(ls "$$folder" | tail -n 1)"
	    exit 0
	fi
	[ -z "$$(pids worldserver)$$(pids authserver)" ] || die "the server is running. Type first: make stop"
	for name in acore_auth acore_characters; do
	    [ -s "$$folder/$(BACKUP)/$$name.sql.gz" ] || die "$$name is not in the backup $(BACKUP). Type: make restore"
	done
	gzip -t "$$folder/$(BACKUP)"/*.sql.gz || die "this backup is damaged. Nothing is changed."
	echo "First a backup of what is there now:"
	$(MAKE) --no-print-directory backup
	for name in $(BACKUP_DATABASES); do
	    if [ ! -s "$$folder/$(BACKUP)/$$name.sql.gz" ]; then continue; fi
	    echo "Putting back $$name..."
	    MYSQL_PWD=acore mysql -h 127.0.0.1 -u acore -e "DROP DATABASE IF EXISTS $$name;
	        CREATE DATABASE $$name DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci" \
	        || die "MySQL gave an error, see above."
	    gzip -dc "$$folder/$(BACKUP)/$$name.sql.gz" | MYSQL_PWD=acore mysql -h 127.0.0.1 -u acore "$$name" \
	        || die "$$name is not complete. Put the backup of a moment ago back, its name is above."
	done
	printf '\nThe backup of %s is back. Type: make start\n' "$(BACKUP)"

check-folder:
	@$(FUNCTIONS)
	[[ "$(MODULE)" == */modules/mod-playerbots ]] \
	    || die "this folder has to be <core>/modules/mod-playerbots. See step 1 of the README."

check-core: check-folder
	@$(FUNCTIONS)
	[ -f "$(CORE)/acore.sh" ] || die "the core is missing. Type first: make download"
	grep -qs CustomSlots "$(CORE)/src/server/game/Entities/Player/Player.h" \
	    || die "this is the wrong core. Look at CORE_REPO in Makefile.env, and see step 3 of the README."

check-programs:
	@$(FUNCTIONS)
	for program in clang++ cmake mysql tmux curl unzip; do
	    command -v "$$program" > /dev/null || die "the program $$program is missing. Type first: make deps"
	done

check-built:
	@$(FUNCTIONS)
	[ -x "$(BIN)/worldserver" ] || die "the server is not compiled yet. Type first: make build"

check-client:
	@$(FUNCTIONS)
	[ -d "$(CLIENT_DATA)" ] || die "fill in CLIENT_DATA in Makefile.env: the folder of your game client."

check-stopped:
	@$(FUNCTIONS)
	[ -z "$$(pids worldserver)$$(pids authserver)" ] || die "the server is running. Type first: make stop"
