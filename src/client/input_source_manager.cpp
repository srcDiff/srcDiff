// SPDX-License-Identifier: GPL-3.0-only
/**
 * @file input_source_manager.cpp
 *
 * @copyright Copyright (C) 2026-2026 SDML (www.srcDiff.org)
 *
 * This file is part of the srcDiff Infrastructure.
 */

#include <input_source_manager.hpp>

#include <uri_stream.hpp>
#include <input_source_local.hpp>
#include <null_input_source.hpp>

#include <unified_view.hpp>
#include <side_by_side_view.hpp>

namespace srcdiff {

input_source_manager::input_source_manager(const client_options& options)
   : options(options), input_sources(), stream_manager(options.is_option(OPTION_STRING_SPLITTING)),
     show_input(false), input_count(0), input_skipped(0), input_total(0),
     deltor(), view()  {
}

void input_source_manager::init() {

   // must happen before the output is opened else the input is already overwritten
   if(options.output_filename != "-") {
      for(const std::shared_ptr<input_source>& source : input_sources) {
         std::error_code error;
         if(!source->get_base_path().empty() && std::filesystem::equivalent(source->get_base_path(), options.output_filename, error)) {
            throw std::string("Input source '" + source->get_base_path().string() + "' same as output filename");
         }
      }
   }

   show_input = options.is_option(OPTION_VERBOSE) && !options.is_option(OPTION_QUIET);

   bool is_directory_pair = input_sources.size() == 2
                         && std::filesystem::is_directory(input_sources.front()->get_base_path())
                         && std::filesystem::is_directory(input_sources.back()->get_base_path());

   if(input_sources.size() > 2 || (!input_sources.empty() && input_sources.front()->entry().is_directory())) {
      // may need to check second source
      srcml_archive_disable_solitary_unit(options.archive);
      if(!options.is_option(OPTION_QUIET)) {
         show_input = true;
      }
   }

   // mirrors srcML
   if(options.output_options.url) {
      srcml_archive_set_url(options.archive, options.output_options.url->c_str());
   } else if(is_directory_pair) {
      std::string url = input_sources.front()->get_base_path().generic_string() + '|' + input_sources.back()->get_base_path().generic_string();
      srcml_archive_set_url(options.archive, url.c_str());
   }

   if(options.output_options.version && !srcml_archive_is_solitary_unit(options.archive)) {
      srcml_archive_set_version(options.archive, options.output_options.version->c_str());
   }

   deltor = std::make_unique<class deltor>(options.output_options);

   const client_options::view_options_t& view_options = options.view_options;
   if(options.is_option(OPTION_UNIFIED_VIEW)) {

     view = std::make_unique<unified_view>(
              options.output_filename,
              view_options.syntax_highlight,
              view_options.theme,
              options.is_option(OPTION_IGNORE_ALL_WHITESPACE),
              options.is_option(OPTION_IGNORE_WHITESPACE),
              options.is_option(OPTION_IGNORE_COMMENTS),
              options.is_option(OPTION_HTML_VIEW),
              view_options.unified_view_context);

   } else if(options.is_option(OPTION_SIDE_BY_SIDE_VIEW)) {

     view = std::make_unique<side_by_side_view>(
              options.output_filename,
              view_options.syntax_highlight,
              view_options.theme,
              options.is_option(OPTION_IGNORE_ALL_WHITESPACE),
              options.is_option(OPTION_IGNORE_WHITESPACE),
              options.is_option(OPTION_IGNORE_COMMENTS),
              options.is_option(OPTION_HTML_VIEW),
              view_options.side_by_side_tab_size);

   }
}

input_source_manager::~input_source_manager() {
}

void input_source_manager::append_source(std::shared_ptr<input_source> input) {
    input_sources.push_back(input);
}

input_source_manager::operator bool(){
   return input_sources.size() > 1 || (!input_sources.empty() && input_sources.back()->is_single_source());
}

void input_source_manager::process_files_from() {

   const char FILELIST_COMMENT = '#';

   try {

      // translate all the filenames listed in the named file
      input_source_local::input_context* context = input_source_local::open(options.files_from_name->c_str());
      uri_stream<input_source_local> uriinput(context);

      const char* c_line = 0;
      while ((c_line = uriinput.readline())) {

         std::string line = c_line;

         int white_length = strspn(line.c_str(), " \t\f");
         line.erase(0, white_length);

         // skip blank lines or comment lines
         if (line.empty() || line[0] == FILELIST_COMMENT) continue;

         std::string original_path = line.substr(0, line.find('|'));
         std::string modified_path = line.substr(line.find('|') + 1);

         std::shared_ptr<input_source> original_source = !original_path.empty()? std::make_shared<input_source_local>(options.archive, options.output_filename, original_path) : (std::shared_ptr<input_source>)std::make_shared<null_input_source>(options.archive);
         input_sources.push_back(original_source);

         std::shared_ptr<input_source> modified_source = !modified_path.empty()? std::make_shared<input_source_local>(options.archive, options.output_filename, modified_path) : (std::shared_ptr<input_source>)std::make_shared<null_input_source>(options.archive);
         input_sources.push_back(modified_source);
       }

   } catch (uri_stream_error) {
      fprintf(stderr, "error: file/URI \'%s\' does not exist.\n", options.files_from_name->c_str());
      exit(EXIT_FAILURE);
   }

}

void input_source_manager::process_directory(std::shared_ptr<input_source> original_source, std::shared_ptr<input_source> modified_source) {

   std::filesystem::directory_entry modified_entry  = modified_source? modified_source->entry() : std::filesystem::directory_entry();
   std::filesystem::directory_entry original_entry  = original_source? original_source->entry() : std::filesystem::directory_entry();

   // if exhausted source is_directory is false
   while(original_entry.is_directory() || modified_entry.is_directory()) {

      std::optional<std::string> original_subpath = *original_source? original_entry.path().lexically_relative(original_source->get_base_path()).generic_string() : std::optional<std::string>();
      std::optional<std::string> modified_subpath = *modified_source? modified_entry.path().lexically_relative(modified_source->get_base_path()).generic_string() : std::optional<std::string>();

      // don't report directories until processed all less-than files (equal in odd case where file and dir have same name)
      if(*original_source && !original_entry.is_directory() && original_subpath <= modified_subpath) break;
      if(*modified_source && !modified_entry.is_directory() && modified_subpath <= original_subpath) break;

      std::string original_input_str;
      std::string modified_input_str;
      if (!modified_entry.is_directory()) {
         original_input_str = original_entry.path().generic_string();

         original_source->next();
         original_entry = original_source->entry();

      } else if(!original_entry.is_directory()) {
         modified_input_str = modified_entry.path().generic_string();

         modified_source->next();
         modified_entry = modified_source->entry();      

      } else if(original_subpath == modified_subpath) {

         // what if one is a dir and other is a file?
         original_input_str = original_entry.path().generic_string();
         modified_input_str = modified_entry.path().generic_string();

         original_source->next();
         original_entry = original_source->entry();

         modified_source->next();
         modified_entry = modified_source->entry();

      } else if(original_subpath < modified_subpath) {
         original_input_str = original_entry.path().generic_string();
      
         original_source->next();
         original_entry = original_source->entry();

      } else {
         modified_input_str = modified_entry.path().generic_string();

         modified_source->next();
         modified_entry = modified_source->entry();
      }

      if(show_input) {
         ++input_skipped;
         ++input_total;
         std::cout << "- " << original_input_str << '|' << modified_input_str << '\n';
      }

   }

}

srcml_unit* input_source_manager::process_file(std::shared_ptr<input_source> original_source, std::shared_ptr<input_source> modified_source) {

   std::filesystem::directory_entry original_entry  = original_source? original_source->entry() : std::filesystem::directory_entry();
   std::filesystem::directory_entry modified_entry  = modified_source? modified_source->entry() : std::filesystem::directory_entry();

   std::optional<std::string> original_subpath = *original_source? original_entry.path().lexically_relative(original_source->get_base_path()).generic_string() : std::optional<std::string>();
   std::optional<std::string> modified_subpath = *modified_source? modified_entry.path().lexically_relative(modified_source->get_base_path()).generic_string() : std::optional<std::string>();

   std::shared_ptr<abstract_input_stream> original_stream = original_source->stream();
   std::shared_ptr<abstract_input_stream> modified_stream = modified_source->stream();

   const char* language = srcml_archive_get_language(options.archive);
   if(original_subpath == modified_subpath) {

      language = language? language : srcml_archive_check_extension(options.archive, original_entry.path().generic_string().c_str());

      original_source->next();
      modified_source->next();
   } else if(!modified_subpath || (original_subpath && original_subpath < modified_subpath)) {

      language = language? language : srcml_archive_check_extension(options.archive, original_entry.path().generic_string().c_str());

      original_source->next();
      modified_subpath = std::optional<std::string>();
      modified_stream = std::make_shared<input_stream_base>(std::optional<std::string>());
   } else {   

      language = language? language : srcml_archive_check_extension(options.archive, modified_entry.path().generic_string().c_str());

      original_subpath = std::optional<std::string>();
      original_stream = std::make_shared<input_stream_base>(std::optional<std::string>());
      modified_source->next();
   }

   if(show_input) {
      if(!language) {
         ++input_skipped;
         std::cout << "- " << (original_subpath? original_entry.path().generic_string() : "") << '|' << (modified_subpath? modified_entry.path().generic_string() : "") << '\n';
      } else {
         ++input_count;
         std::cout << input_count << " " << (original_subpath? original_entry.path().generic_string() : "") << '|' << (modified_subpath? modified_entry.path().generic_string() : "") << '\n';
      }
   }

   // keep both on as long as a one still has streams
   if(*original_source || *modified_source) {
      input_sources.push_front(modified_source);
      input_sources.push_front(original_source);
   }

   if(!language) return nullptr;

   stream_manager.append_original_stream(original_stream);
   stream_manager.append_modified_stream(modified_stream);

   return deltor->create(options.archive, stream_manager);
}

void input_source_manager::process_unit(srcml_unit* srcdiff_unit) {
   if(!srcdiff_unit) return;

   if(!view) {
       srcml_archive_write_unit(options.archive, srcdiff_unit);
   } else {
       std::string srcdiff = srcml_unit_get_srcml(srcdiff_unit);
       view->transform(srcdiff, "UTF-8");
   }

   srcml_unit_free(srcdiff_unit);
}

void input_source_manager::consume() {
   assert(bool(*this));

   // first source is original/second is modified
   // check if more and put in while, and
   // add error handling, correction, directory, concurrent, possibly separate input streams, parallelism
   std::shared_ptr<input_source> original_source = input_sources.front();
   input_sources.pop_front();

   srcml_unit* srcdiff_unit = nullptr;
   if(!original_source->is_single_source()) {

      std::shared_ptr<input_source> modified_source = input_sources.front();
      input_sources.pop_front();

      if(original_source->is_missing() && modified_source->is_missing()) {
         throw std::string("Input sources '" + original_source->get_base_path().string() + "' and '" + modified_source->get_base_path().string() + "' could not be opened");
      } else if(original_source->is_missing()) {
         throw std::string("Input source '" + original_source->get_base_path().string() + "' could not be opened");
      } else if(modified_source->is_missing()) {
         throw std::string("Input source '" + modified_source->get_base_path().string() + "' could not be opened");
      }

      process_directory(original_source, modified_source);

      if(!*original_source && !*modified_source) return;

      srcdiff_unit = process_file(original_source, modified_source);
   } else {

      if(original_source->is_missing()) {
         throw std::string("Input source '" + original_source->get_base_path().string() + "' could not be opened");
      }

      srcml_archive* read_archive = srcml_archive_create();
      srcml_archive_read_open_filename(read_archive, original_source->get_base_path().string().c_str());
      srcdiff_unit = srcml_archive_read_unit(read_archive);
      srcml_archive_close(read_archive);
      srcml_archive_free(read_archive);
   }

   process_unit(srcdiff_unit);

}

}
