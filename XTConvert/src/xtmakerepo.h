/*
 * XTMakeRepo - a tool to package asset packs and episodes for TheXTech game engine.
 * Copyright (c) 2026 ds-sloth
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <string>

namespace XTConvert
{

struct MakeRepoSpec
{
    std::string input_path;
    std::string destination;
    std::string base_repo_path;
};

bool MakeRepo(const MakeRepoSpec& spec);

} // namespace XTConvert
