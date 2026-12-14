/*
 * XTConvert - a tool to package asset packs and episodes for TheXTech game engine.
 * Copyright (c) 2024-2026 ds-sloth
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

#include <cinttypes>
#include <QString>
// #include <QFileInfo>
#include <QDir>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QDirIterator>
// #include <QDateTime>
// #include <QSettings>
// #include <QCryptographicHash>

#include <IniProcessor/ini_processing.h>

// #include <fcntl.h>

#include <pge_qt_compat.h>

// #include "archive.h"
// #include "archive_entry.h"

// #include "lz4_pack.h"
// #include "libromfs3ds.h"
// #include "libtex3ds.h"
// #include "spc2it.h"
// #include "mmutil.h"
// #include "misc.h"

// #include "graphics_load.h"
// #include "texconv.h"
// #include "export_tpl.h"
// #include "export_audio.h"
// #include "has_no_mask.h"
#include "extract_archive.h"

// #include "episode_box.h"

#include "libxtconvert.h"
#include "xtmakerepo.h"
#include "mbediso.h"


namespace XTConvert
{

bool load_phys_hash_and_size(uint32_t& hash, uint32_t& size, const QString& path)
{
    QFile file_in(path);
    if(!file_in.open(QIODevice::ReadOnly))
        return false;

    size = (uint32_t)file_in.size();

    file_in.seek(file_in.size() - 4);
    QByteArray hash_bytes = file_in.read(4);

    if(hash_bytes.size() != 4)
        return false;

    hash = ((uint32_t)(uint8_t)hash_bytes[0])
        | ((uint32_t)((uint8_t)hash_bytes[1]) <<  8)
        | ((uint32_t)((uint8_t)hash_bytes[2]) << 16)
        | ((uint32_t)((uint8_t)hash_bytes[3]) << 24);

    return true;
}

std::string read_file_mbediso(mbediso_fs* archive, const char* filename)
{
    std::string ret;

    mbediso_file* f = mbediso_fopen(archive, filename);
    if(f)
    {
        size_t file_size = mbediso_fsize(f);
        try
        {
            ret.resize(file_size);
        }
        catch(std::bad_alloc&)
        {
            mbediso_fclose(f);
            return ret;
        }

        size_t read_size = mbediso_fread(f, &ret[0], 1, file_size);
        ret.resize(read_size);

        mbediso_fclose(f);
    }

    return ret;
}

bool write_file(const QString& out_path, const std::string& data)
{
    QFile file_out(out_path);
    if(!file_out.open(QIODevice::WriteOnly) || !file_out.write(QByteArray::fromStdString(data)))
        return false;

    return true;
}

bool MakeRepo(const MakeRepoSpec& spec)
{
    // 1. INITIALIZE REPO DIR
    QTemporaryDir temp_repo_dir_owner;
    QDir repo_dir;

    if(!temp_repo_dir_owner.isValid())
    {
        printf("Error: Failed to create temporary directory for repository\n");
        return false;
    }

    repo_dir.setPath(temp_repo_dir_owner.path());

    // 2. EXTRACT BASE REPO
    uint32_t _junk;
    if(!spec.base_repo_path.empty() && !extract_archive_file(repo_dir.path().toUtf8().data(), spec.base_repo_path.c_str(), _junk))
    {
        printf("Error: Failed to extract base repository\n");
        return false;
    }

    // 3. PROCESS INPUT DIR
    QDir input_dir;
    input_dir.setPath(QString::fromStdString(spec.input_path));
    input_dir.setFilter(QDir::NoDotAndDotDot | QDir::Files);

    QDirIterator it(input_dir, QDirIterator::FollowSymlinks);
    while(it.hasNext())
    {
        QString abs_path = it.next();
        QString ep_id = input_dir.relativeFilePath(abs_path);

        if(!ep_id.endsWith(".xte"))
        {
            printf("Debug: Skipping non-.xte file [%s]\n", abs_path.toUtf8().data());
            continue;
        }

        // strip ".xte" extension
        ep_id.resize(ep_id.size() - 4);

        // strip platform-specific extension
        if(ep_id.endsWith(".3ds") || ep_id.endsWith(".wii") || ep_id.endsWith(".dsi"))
            ep_id.resize(ep_id.size() - 4);

        QString ep_dir = repo_dir.filePath(ep_id);
        QString hashes_dir = ep_dir + "/hashes/";


        uint32_t phys_hash = 0;
        uint32_t ep_size = 0;
        std::string update_date;
        uint32_t source_hash = 0;
        bool has_source_hash = false;
        std::string hash_filename = "12345678.ini ";
        std::string ep_title;

        // extract episode metadata
        if(!load_phys_hash_and_size(phys_hash, ep_size, abs_path))
        {
            printf("Warning: skipping invalid archive [%s]\n", abs_path.toUtf8().data());
            continue;
        }

        mbediso_fs* archive = mbediso_openfs_file(abs_path.toUtf8().data(), false);
        if(!archive)
        {
            printf("Warning: Skipping invalid archive [%s]\n", abs_path.toUtf8().data());
            continue;
        }

        {
            std::string meta_ini = read_file_mbediso(archive, "_meta.ini");

            if(meta_ini.empty())
            {
                printf("Warning: Skipping archive [%s]: could not read _meta.ini\n", abs_path.toUtf8().data());
                goto cleanup_it;
            }

            if(!repo_dir.mkdir(ep_dir) || !repo_dir.mkdir(hashes_dir))
            {
                printf("Error: on archive [%s]: could not create ep_dir [%s]\n", abs_path.toUtf8().data(), ep_id.toUtf8().data());
                return false;
            }

            {
                if(!write_file(ep_dir + "/_meta.ini", meta_ini))
                {
                    printf("Error: on archive [%s]: could not save _meta.ini\n", abs_path.toUtf8().data());
                    return false;
                }
            }

            IniProcessing meta((ep_dir + "/_meta.ini").toStdString());
            meta.beginGroup("content");
            meta.read("update-date", update_date, update_date);

            if(meta.hasKey("source-hash"))
            {
                has_source_hash = true;
                meta.read("source-hash", source_hash, source_hash);
            }

            meta.read("title", ep_title, ep_title);
            meta.setValue("filesize", ep_size);

            meta.beginGroup("properties"); // deprecated properties section
            meta.read("title", ep_title, ep_title);

            meta.writeIniFile();
        }

        {
            // copy screenshots in various formats
            std::string screenshot;
            screenshot = read_file_mbediso(archive, "_screenshot.png");
            if(!screenshot.empty())
                write_file(ep_dir + "/_screenshot.png", screenshot);

            screenshot = read_file_mbediso(archive, "_screenshot.t3x");
            if(!screenshot.empty())
                write_file(ep_dir + "/_screenshot.t3x", screenshot);

            screenshot = read_file_mbediso(archive, "_screenshot.tpl");
            if(!screenshot.empty())
                write_file(ep_dir + "/_screenshot.tpl", screenshot);

            screenshot = read_file_mbediso(archive, "_screenshot.dsg");
            if(!screenshot.empty())
                write_file(ep_dir + "/_screenshot.dsg", screenshot);

            screenshot = read_file_mbediso(archive, "_screenshot.t3x.size");
            if(!screenshot.empty())
                write_file(ep_dir + "/_screenshot.t3x.size", screenshot);

            screenshot = read_file_mbediso(archive, "_screenshot.tpl.size");
            if(!screenshot.empty())
                write_file(ep_dir + "/_screenshot.tpl.size", screenshot);

            screenshot = read_file_mbediso(archive, "_screenshot.dsg.size");
            if(!screenshot.empty())
                write_file(ep_dir + "/_screenshot.dsg.size", screenshot);
        }

        {
            // write hash info
            snprintf(&hash_filename[0], 13, "%08" PRIx32 ".ini", phys_hash);
            hash_filename.resize(12);

            std::string hash_data;
            hash_data += "update-date = ";
            hash_data += update_date;
            hash_data += '\n';

            if(has_source_hash)
            {
                hash_data += "source_hash = ";
                hash_data += std::to_string(source_hash);
                hash_data += '\n';
            }

            QFile hash_info_file(hashes_dir + hash_filename.c_str());
            if(!hash_info_file.open(QIODevice::WriteOnly) || !hash_info_file.write(QByteArray::fromStdString(hash_data)))
            {
                printf("Error: on archive [%s]: could not save _meta.ini\n", abs_path.toUtf8().data());
                return false;
            }
        }

        printf("  Success: %s (%08" PRIx32 ") - \"%s\"\n", ep_id.toUtf8().data(), phys_hash, ep_title.c_str());


cleanup_it:
        mbediso_closefs(archive);
    }

    // 4. PACK OUTPUT REPO
    if(!XTConvert::PackXTA(spec.destination, repo_dir.path().toStdString()))
    {
        printf("Error: Failed to pack repository");
        return false;
    }

    return true;
}

} // namespace XTConvert
