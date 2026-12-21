--[[
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 * SPDX-FileCopyrightText: Copyright (c) 2025 SoftAtHome
 *
 * ---------------------------------------------------------------------------
 *
 * File: prpl-backup.lua
 *
 * Description:
 *   Lua script for SWUpdate handling pre-installation and post-installation
 *   tasks during a software update.
 *
 *   Features:
 *     - Provides syslog-based logging with contextual trace information
 *     - Performs configuration backup via LAMX IPC before installation
 *     - Skips backup when system booted the inactive bank
 *     - Executes post-install actions:
 *         * Triggers system reset via "reset_soft" if available
 *         * Falls back to "firstboot -y" otherwise
 *
 *   Intended usage:
 *     Integrated as a Lua script in SWUpdate to ensure system state
 *     preservation and controlled reboot behavior after updates.
 *
 * ---------------------------------------------------------------------------
]]

local levels =  { warning = { name = "warning", tags = "!" },
            errors = { name = "err", tags = "x"},
            info = { name = "info", tags = "i"} }

function syslog_print(level, message)
  local info = debug.getinfo(2, "Sl")
  os.execute('/usr/bin/logger -p '.. level.name ..' "swu_log - ['.. level.tags ..'][TRACE] : ' .. info.short_src ..'('.. info.currentline ..'): ' .. message .. '"')
end

function command_exists(command)
    local f = io.popen("command -v " .. command)
    local result = f:read("*a")
    f:close()
    return result ~= ""
end

function get_booted_bank()
    local path = "/proc/device-tree/chosen/u-boot,booted-bank"
    local f = io.open(path, "rb")
    if not f then
        return nil
    end

    local content = f:read("*a")
    f:close()

    if content then
        -- Remove trailing NULL character
        content = content:gsub("%z", "")
    end

    return content
end

function backup()
    local lamx = require 'lamx'
    lamx.auto_connect("protected")

    local pcm_server_obj = lamx.bus.call("PersistentConfiguration.", "Backup", {}, 30)
    if pcm_server_obj then
        syslog_print(levels.info, "Backup succeeded")
    else
        syslog_print(levels.errors, "Backup failed")
    end
end

function preinst()
    -- Check the booted bank
    local bank = get_booted_bank()
    if not bank then
        syslog_print(levels.errors, "Cannot read booted bank. Skipping Backup.")
        return true
    end

    -- Only backup if bank is exactly "active"
    if bank == "active" then
        if pcall(backup) then
            syslog_print(levels.info, "Backup succeeded")
        else
            syslog_print(levels.errors, "Backup failed")
        end
    else
        syslog_print(levels.warning, "Booted from " .. bank .. ". Skipping Backup.")
    end

    return true
end

function postinst()
    -- Check if "reset_soft" command exists
    if command_exists("reset_soft") then
        print("Running reset_soft")
        os.execute("reset_soft")
    else
        print("reset_soft command not found, running firstboot -y")
        os.execute("firstboot -y")
    end

    return true
end
