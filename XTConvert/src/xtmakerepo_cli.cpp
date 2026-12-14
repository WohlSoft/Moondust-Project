/*
 * XTMakeRepo - a tool to create episode repositories for SMBX game engines.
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

#include <locale>
#include <iostream>
#include <stdio.h>

#include <Utf8Main/utf8main.h>
#include <tclap/CmdLine.h>
#include "xtmakerepo.h"
#include "version.h"

int main(int argc, char** argv)
{
    XTConvert::MakeRepoSpec s;

    try
    {
        // Define the command line object.
        TCLAP::CmdLine  cmd(V_FILE_DESC "\n"
                            "Copyright (c) 2026 ds-sloth\n"
                            "This program is distributed under the GNU GPLv3+ license\n", ' ', V_FILE_VERSION V_FILE_RELEASE);

        TCLAP::UnlabeledValueArg<std::string> inputPath("input-dir",
                "Path to input directory (should contain xte episodes, already converted if applicable)",
                true,
                "Directory",
                "/path/to/input/directory");

        TCLAP::UnlabeledValueArg<std::string> outputPath("output-path",
                "Path to output archive",
                true,
                "Output path",
                "/path/to/output.xtr");

        TCLAP::ValueArg<std::string> baseRepo("b", "base-repo",
            "Specify a base repo archive -- the created repo will facilitate updates from the previous repo's contents",
            false, "",
            "/path/to/base.xtr");

        cmd.add(&inputPath);
        cmd.add(&outputPath);
        cmd.add(&baseRepo);

        cmd.parse(argc, argv);

        if((argc <= 1) || !inputPath.isSet() || !outputPath.isSet())
        {
            fprintf(stderr, "\n"
                    "ERROR: Missing input and output paths!\n"
                    "Type \"%s --help\" to display usage.\n\n", argv[0]);
            fflush(stdout);
            return 2;
        }

        s.input_path = inputPath.getValue();
        s.destination = outputPath.getValue();
        s.base_repo_path = baseRepo.getValue();
    }
    catch(TCLAP::ArgException &e)   // catch any exceptions
    {
        std::cerr << "Error: " << e.error() << " for arg " << e.argId() << std::endl;
        return 2;
    }

    return !XTConvert::MakeRepo(s);
}
