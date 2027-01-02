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
# An eighth of the memory, from 1 to 5 GB: 5 is enough for 3,000 bots.
ifeq ($(strip $(MYSQL_MEMORY_GB)),)
    MYSQL_MEMORY_GB := $(shell awk '/^MemTotal/ { gb = int($$2 / 8000000 + 0.5); \
                print (gb < 1) ? 1 : (gb > 5) ? 5 : gb }' /proc/meminfo)
endif
# The name as a text in SQL: Bob's server
QUOTE    := '
SQL_NAME := $(subst $(QUOTE),$(QUOTE)$(QUOTE),$(subst ",,$(REALM_NAME)))

SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.NOTPARALLEL:
.DEFAULT_GOAL := help
.PHONY: help download deps install database mysql-config build build-debug download-map playerbot-map client-map \
        node-images config menu start start-debug console console-auth stop backup restore delete-bots \
        delete-auctions check format check-warnings check-folder check-core check-programs check-built check-client \
        check-stopped

# What `make backup` copies: the accounts, the characters, and what the bots remember.
BACKUP_DATABASES := acore_auth acore_characters acore_playerbots

define HELP

  INSTALL a new server, in this order. Your settings are in Makefile.env
    1. make download              download the core, and the newest version of the bots
    2. make deps                  install the programs that are needed (Ubuntu)
    3. make install               these six steps in one go:
         - make database          make the database user and the databases
         - make mysql-config      make MySQL fast enough for bots
         - make build             compile the core and the bots
         - make download-map      download the maps
         - make config            make the settings files
         - make menu              after it, "menu" does the same as "make" and works in every folder
    4. make playerbot-map         make better walking maps for the bots, without a game client
    5. make start                 start the server

  EVERY DAY
    make start                    start the server
    make console                  look at the server. Leave it with Ctrl+B and then D. Hold Shift to select text
    make console-auth             the same for the login server
    make stop                     save everything and stop the server
    make backup                   copy your accounts, characters and bots
    make restore                  show your backups, and put one back

  UPDATE to the newest version
    make stop && make backup && make download && make build && make config && make start
    Does it say that your maps are too old? Then: make download-map && make playerbot-map && make start

  OPTIONAL
    make client-map               make all maps from your own game client (CLIENT_DATA in Makefile.env)
    make node-images              draw the travel nodes of the bots on a map of the world and of each dungeon

  BEGIN AGAIN, with the server stopped. Without SURE=yes these two only show what would go
    make delete-bots SURE=yes     delete all random bots. The next start makes new ones
    make delete-auctions SURE=yes delete all auctions of the bots, a player gets the gold of a bid back.
                                  With the server running: .playerbots ah clear in the game, but that keeps those
                                  with a bid

  FIND A CRASH
    make build-debug              compile a slow server that shows everything to the debugger
    make start-debug              start the server in the debugger (GDB)

  CHANGE THE CODE
    make check                    check the code standard. The rules: wiki/Code-Standard.md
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

sql() { MYSQL_PWD=acore mysql -h 127.0.0.1 -u acore -N "$$@"; }

# The condition in SQL for an account of the bots, the same as in the server: the prefix of playerbots.conf and a number.
bot_account() {
    local prefix
    prefix="$$(sed -n 's/^Playerbots\.RandomBotAccount\.Prefix *= *"\([^"]*\)".*/\1/p' "$(ETC)/modules/playerbots.conf")"
    [[ "$${prefix:=rndbot}" =~ ^[A-Za-z0-9]+$$ ]] || die "RandomBotAccount.Prefix may only have letters and numbers."
    printf "a.username REGEXP '^%s[0-9]+$$'" "$$prefix"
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

# open_console <session> <command>: with the mouse wheel, and 50,000 lines to look back. Only for this session. The limit
# counts for a window that is made after it, so the first window is there for a moment only.
open_console() {
    local first
    first="$$(tmux new-session -d -P -F '#{window_id}' -s "$$1" -c "$(BIN)" "sleep 60")"
    tmux set-option -t "=$$1:" mouse on
    tmux set-option -t "=$$1:" history-limit 50000
    tmux new-window -t "=$$1:" -c "$(BIN)" "$$2"
    tmux kill-window -t "$$first"
}

# look_at <session>
look_at() {
    tmux has-session -t "=$$1" 2> /dev/null || die "the server does not run. Type: make start"
    TMUX= tmux attach -t "=$$1"
}

# map_version <folder> <ending> <place of the number in the file>: the version of the maps that are there
map_version() {
    local file
    file="$$(find "$(BIN)/$$1" -name "*.$$2" -print -quit 2> /dev/null)"
    if [ -n "$$file" ]; then od -An -tu4 -j"$$3" -N4 "$$file" | tr -d ' '; fi
}

# check_map_version <folder> <version that is there> <version that the server needs>: it does not start with others
check_map_version() {
    if [ -n "$$2" ] && [ -n "$$3" ] && [ "$$2" != "$$3" ]; then
        die "your $$1 have version $$2, and this server needs version $$3. Type: make download-map, and then" \
            "make playerbot-map. Or make all maps from your own game client: make client-map"
    fi
}

check_maps() {
    local needed
    needed="$$(sed -n 's/^const uint32 MapVersionMagic *= *\([0-9]*\);.*/\1/p' \
        "$(CORE)/src/server/game/Grids/GridTerrainData.h")"
    check_map_version maps "$$(map_version maps map 4)" "$$needed"
}

check_walking_maps() {
    local needed
    needed="$$(sed -n 's/^#define MMAP_VERSION *\([0-9]*\).*/\1/p' "$(CORE)/src/common/Collision/Maps/MapDefines.h")"
    check_map_version mmaps "$$(map_version mmaps mmtile 8)" "$$needed"
}

# Old files that the new maps do not have would stay after a download. A server of this version cannot use them.
put_old_maps_aside() {
    local folder old="$(BIN)/old_maps"
    if (check_maps && check_walking_maps) 2> /dev/null; then return; fi
    [ ! -e "$$old" ] || die "there are old maps in $$old already. Look at them, and delete or move that folder"
    mkdir "$$old"
    # With data-version the download of the core would say that the maps are there already.
    for folder in maps vmaps mmaps data-version; do
        if [ -e "$(BIN)/$$folder" ]; then mv "$(BIN)/$$folder" "$$old/"; fi
    done
    echo "Your old maps are in $$old now. You can delete them when the new server works."
}

# start_servers <command of the worldserver>
start_servers() {
    local name second
    [ -f "$(ETC)/worldserver.conf" ] || die "the settings files are missing. Type first: make config"
    [ -d "$(BIN)/mmaps" ] || die "the maps are missing. Type first: make download-map"
    if grep -qs unfinished "$(BIN)/data-version"; then
        die "the maps are not complete. Type again: make playerbot-map, or make client-map"
    fi
    check_maps
    check_walking_maps
    for name in auth world; do tmux kill-session -t "=bots-$$name" 2> /dev/null || true; done

    # The authserver goes first: at the first start it makes the database with the realm.
    open_console bots-auth "'$(CORE)/acore.sh' run-authserver; exec bash"
    for second in {1..120}; do
        if ss -ltnp | grep "pid=$$(pids authserver)," > /dev/null; then break; fi
        [ "$$second" -lt 120 ] || die "the authserver does not start. Look why with: tmux attach -t bots-auth"
        sleep 1
    done
    MYSQL_PWD=acore mysql -h 127.0.0.1 -u acore acore_auth \
        -e "UPDATE realmlist SET name = '$(SQL_NAME)', address = '$(REALM_IP)' WHERE id = 1" \
        || die "could not set the name and the address of the realm."

    open_console bots-world "$$1; exec bash"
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

install: database mysql-config build download-map config menu
	@printf '\nEverything is installed. Next: make start\n'

# One line in ~/.bashrc, so that these commands work in every folder: menu, menu start, menu stop. The mark at its end
# finds it again: a second time this replaces the line.
menu: check-folder
	@file="$$HOME/.bashrc"
	mark='# menu of mod-playerbots'
	touch "$$file"
	sed -i --follow-symlinks "/$$mark$$/d" "$$file"
	if [ -n "$$(tail -c 1 "$$file")" ]; then echo >> "$$file"; fi
	printf 'alias menu=%q  %s\n' "make --no-print-directory -C $$(printf '%q' "$(MODULE)")" "$$mark" >> "$$file"
	printf '\nOpen a new terminal. Then "menu" works in every folder: menu, menu start, menu stop.\n'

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

# Our settings are in a file of their own. The README explains each line. Does MySQL not start with them? Then the old
# content of that file comes back.
mysql-config: check-programs check-stopped
	@$(FUNCTIONS)
	file=/etc/mysql/mysql.conf.d/zz-acore.cnf
	if [ "$(MYSQL_MEMORY_GB)" = 0 ]; then
	    echo "MYSQL_MEMORY_GB is 0 in Makefile.env, so MySQL stays as it is."
	    exit 0
	fi
	[[ "$(MYSQL_MEMORY_GB)" =~ ^[1-9][0-9]*$$ ]] || die "MYSQL_MEMORY_GB in Makefile.env has to be a whole number."
	version="$$(sudo mysql -N -e 'SELECT VERSION()')" || die "MySQL does not run. Type: sudo service mysql start"
	[[ "$$version" != *MariaDB* ]] || die "this is MariaDB. These settings are for MySQL."
	[ "$$(printf '8.0.30\n%s\n' "$${version%%-*}" | sort -V | head -n 1)" = 8.0.30 ] \
	    || die "MySQL $$version is too old for these settings. They need 8.0.30 or later."
	[ -z "$$(sudo mysql -N -e 'SHOW REPLICAS')" ] || die "another server copies this MySQL, and needs its list of changes."
	new="$$(cat <<-CNF
	# Made by make mysql-config of mod-playerbots, which writes this file again. Put your own settings in another file.
	# Why each line: see the README. To go back: delete this file, and restart MySQL.
	[mysqld]
	disable_log_bin
	innodb_flush_log_at_trx_commit = 2
	innodb_buffer_pool_size = $(MYSQL_MEMORY_GB)G
	innodb_redo_log_capacity = 2G
	CNF
	)"
	old="$$(cat "$$file" 2> /dev/null || true)"
	if [ "$$new" != "$$old" ]; then
	    echo "$$new" | sudo tee "$$file" > /dev/null
	    if ! sudo service mysql restart; then
	        echo "$$old" | sudo tee "$$file" > /dev/null
	        sudo service mysql restart || true
	        die "MySQL does not start with these settings, so the old ones are back. Look at /var/log/mysql/error.log"
	    fi
	fi
	printf '\nMySQL %s now has %s GB of memory for its data.\n' "$$version" \
	    "$$(sudo mysql -N -e 'SELECT ROUND(@@innodb_buffer_pool_size / 1073741824)')"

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
	put_old_maps_aside
	"$(CORE)/acore.sh" client-data
	[ -d "$(BIN)/mmaps" ] || die "the download failed. Try it again: make download-map"
	printf '\nThe maps are ready.\n'

playerbot-map: check-built check-stopped
	@$(FUNCTIONS)
	[ -d "$(BIN)/vmaps" ] || die "the maps are missing. Type first: make download-map"
	check_maps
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
	look_at bots-world

console-auth:
	@$(FUNCTIONS)
	look_at bots-auth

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

# The server does this itself (Playerbots.DeleteRandomBotAccounts): it deletes its bots at the start, and stops.
delete-bots: check-built check-stopped
	@$(FUNCTIONS)
	bot="$$(bot_account)"
	accounts="$$(sql -e "SELECT COUNT(*) FROM acore_auth.account a WHERE $$bot")" || die "MySQL gave an error, see above."
	bots="$$(sql -e "SELECT COUNT(*) FROM acore_characters.characters c JOIN acore_auth.account a ON a.id = c.account
	    WHERE $$bot")" || die "MySQL gave an error, see above."
	printf '%s bots on %s accounts. Players and their own characters stay.\n' "$$bots" "$$accounts"
	if [ "$(SURE)" != yes ]; then printf '\nDelete these bots:  make delete-bots SURE=yes\n'; exit 0; fi
	$(MAKE) --no-print-directory backup
	printf '\nThe server starts, deletes its bots and stops. That takes some minutes.\n\n'
	cd "$(BIN)"
	AC_PLAYERBOTS_DELETE_RANDOM_BOT_ACCOUNTS=1 ./worldserver || true
	[ "$$(sql -e "SELECT COUNT(*) FROM acore_auth.account a WHERE $$bot")" = 0 ] || die "some bots are still there, see above."
	printf '\nAll bots are gone. The next start makes new ones: make start\n'

# Also those of characters that no longer exist. The item in an auction goes too, it belongs to nobody any more. Players
# get back the gold that they bid on it.
delete-auctions: check-built check-stopped
	@$(FUNCTIONS)
	bot="$$(bot_account)"
	from="FROM acore_characters.auctionhouse h LEFT JOIN acore_characters.characters c ON c.guid = h.itemowner
	    LEFT JOIN acore_auth.account a ON a.id = c.account WHERE a.id IS NULL OR $$bot"
	bots="$$(sql -e "SELECT COUNT(*) $$from")" || die "MySQL gave an error, see above."
	all="$$(sql -e 'SELECT COUNT(*) FROM acore_characters.auctionhouse')"
	printf '%s auctions of bots. Those of players stay: %s.\n' "$$bots" "$$(( all - bots ))"
	if [ "$(SURE)" != yes ]; then printf '\nDelete those of the bots:  make delete-auctions SURE=yes\n'; exit 0; fi
	$(MAKE) --no-print-directory backup
	sql acore_characters <<-SQL || die "MySQL gave an error, see above. The auctions are still there."
	CREATE TEMPORARY TABLE bot_auctions (PRIMARY KEY (id)) SELECT h.id, h.itemguid, h.buyguid, h.lastbid $$from;
	START TRANSACTION;
	UPDATE characters c JOIN (SELECT buyguid, SUM(lastbid) AS bids FROM bot_auctions GROUP BY buyguid) b
	    ON b.buyguid = c.guid SET c.money = LEAST(c.money + b.bids, 2147483646);
	DELETE i FROM bot_auctions b STRAIGHT_JOIN item_instance i ON i.guid = b.itemguid;
	DELETE h FROM bot_auctions b STRAIGHT_JOIN auctionhouse h ON h.id = b.id;
	COMMIT;
	SQL
	printf '\nAll auctions of the bots are gone. While the server runs, they put up new ones.\n'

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
