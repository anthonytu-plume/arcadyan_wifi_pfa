--[[
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 * SPDX-FileCopyrightText: Copyright (c) 2025 SoftAtHome
 *
 * ---------------------------------------------------------------------------
 *
 * File: prpl-enable-failover.lua
 *
 * Description:
 *   Lua post-installation hook for SWUpdate.
 *
 *   This script performs post-update system state handling by:
 *     - Checking for the availability of the "fw_setenv" utility
 *     - Enabling the temporary boot failover mechanism by setting the U-Boot
 *       environment variable "failover=1" when supported
 *
 *   If "fw_setenv" is not available, the script logs a message and returns
 *   failure, indicating that failover could not be configured.
 *
 *   Intended usage:
 *     Integrated as a postinst Lua handler in SWUpdate to enable the temporary
 *     failover after images have been flashed.
 *
 * ---------------------------------------------------------------------------
]]

function command_exists(command)
    local f = io.popen("command -v " .. command)
    local result = f:read("*a")
    f:close()
    return result ~= ""
end

function postinst()
    -- Check if "fw_setenv" command exists
    if command_exists("fw_setenv") then
        print("Enabling the temporary failover")
        os.execute("fw_setenv failover 1")
	return true
    else
        print("fw_setenv does not exist, the temporary failover cannot be enabled")
	return false
    end
end
