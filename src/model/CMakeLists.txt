
add_library(model STATIC
  action_sequence_description.cpp
  action_sequence_log_parser.cpp
  csv_logger.cpp
  debug_client_parser.cpp
  debug_log_data.cpp
  debug_log_holder.cpp
  debug_view_data.cpp
  draw_data_holder.cpp
  draw_data_parser.cpp
  features_log.cpp
  features_log_parser.cpp
  field_evaluator_message_parser.cpp
  formation_contents.cpp
  formation_edit_data.cpp
  formation_edit_history.cpp
  game_event_holder.cpp
  game_event_log_parser.cpp
  grid_field_evaluation_data.cpp
  main_data.cpp
  mark_assignment_data.cpp
  mark_cost_features_log.cpp
  mark_cost_features_log_parser.cpp
  monitor_view_data.cpp
  options.cpp
  trainer_data.cpp
  view_holder.cpp
  )


target_include_directories(model
  PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${PROJECT_BINARY_DIR}
  )

target_compile_definitions(model
  PUBLIC
  HAVE_CONFIG_H
  )

target_link_libraries(model
  PUBLIC
  librcsc::rcsc
  )

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(model PRIVATE -W -Wall)
endif()
