# Every example here is deliberately independent of the `project` target's
# own source list -- each links only the specific files it actually needs,
# so a change to an example can never affect how the real server binary
# builds.
#
# Every widget example (see examples/README.md) needs the same core/config/
# net/util plumbing, plus Style/Presets for theming, plus Row/Column as
# containers and Label to display whatever state each demo is tracking --
# common enough across all ~25 of them that it's factored out once here
# rather than duplicated per target. Each target then adds exactly the one
# widget-specific (and occasionally layout-specific) source file its own
# example actually needs, passed as extra arguments to
# add_lumina_widget_example below.
set(LUMINA_WIDGET_EXAMPLE_COMMON_SOURCES
    ${CMAKE_SOURCE_DIR}/src/config/ServerConfig.cpp
    ${CMAKE_SOURCE_DIR}/src/config/ConfigLoader.cpp
    ${CMAKE_SOURCE_DIR}/src/util/Logger.cpp
    ${CMAKE_SOURCE_DIR}/src/util/Network.cpp
    ${CMAKE_SOURCE_DIR}/src/net/TickBroadcaster.cpp
    ${CMAKE_SOURCE_DIR}/src/net/IpFilter.cpp
    ${CMAKE_SOURCE_DIR}/src/core/VNode.cpp
    ${CMAKE_SOURCE_DIR}/src/core/EventRouter.cpp
    ${CMAKE_SOURCE_DIR}/src/core/Diff.cpp
    ${CMAKE_SOURCE_DIR}/src/style/Attributes.cpp
    ${CMAKE_SOURCE_DIR}/src/style/Style.cpp
    ${CMAKE_SOURCE_DIR}/src/style/Presets.cpp
    ${CMAKE_SOURCE_DIR}/src/layouts/Row.cpp
    ${CMAKE_SOURCE_DIR}/src/layouts/Column.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Label.cpp
)

# TARGET_NAME/SOURCE_FILE as before; any further arguments (${ARGN}) are
# extra sources specific to that one example -- typically the widget's own
# src/widgets/*.cpp, occasionally an extra layout like Card.cpp.
function(add_lumina_widget_example TARGET_NAME SOURCE_FILE)
    add_executable(${TARGET_NAME} ${SOURCE_FILE} ${LUMINA_WIDGET_EXAMPLE_COMMON_SOURCES} ${ARGN})
    target_include_directories(${TARGET_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(${TARGET_NAME} PRIVATE
        asio::asio
        unofficial::uwebsockets::uwebsockets
        nlohmann_json::nlohmann_json
        Threads::Threads
    )
    if(LUMINA_ENABLE_SSL)
        target_compile_definitions(${TARGET_NAME} PRIVATE LUMINA_SSL_ENABLED)
    endif()
    # Reuses the main project's www/ (the client-side JS is app-agnostic --
    # nothing about it is specific to any one example) and config/, same
    # copy-next-to-binary reasoning as the `project` target itself.
    add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/www $<TARGET_FILE_DIR:${TARGET_NAME}>/www
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/config $<TARGET_FILE_DIR:${TARGET_NAME}>/config
    )
endfunction()

# One target per widget -- see examples/README.md for the full table and
# for what `--style=dsl|explicit` (default: dsl) selects within each.
add_lumina_widget_example(lumina_example_avatar avatar_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Avatar.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_badge badge_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Badge.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_button button_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_chart chart_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Chart.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_livechart live_chart_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Chart.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/LiveChart.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_logpanel live_log_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/ListView.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/LogPanel.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_notificationcenter notification_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/NotificationCenter.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_checkbox checkbox_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Checkbox.cpp)
add_lumina_widget_example(lumina_example_colorpicker colorpicker_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/ColorPicker.cpp)
add_lumina_widget_example(lumina_example_datepicker datepicker_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/DatePicker.cpp)
add_lumina_widget_example(lumina_example_chip chip_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Chip.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_dialog dialog_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Dialog.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_divider divider_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Divider.cpp)
add_lumina_widget_example(lumina_example_expansion expansion_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Expansion.cpp)
add_lumina_widget_example(lumina_example_image image_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Image.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_label label_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_link link_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Link.cpp)
add_lumina_widget_example(lumina_example_listview listview_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/ListView.cpp)
add_lumina_widget_example(lumina_example_menu menu_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Menu.cpp)
add_lumina_widget_example(lumina_example_numberinput numberinput_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/NumberInput.cpp)
add_lumina_widget_example(lumina_example_picker picker_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Picker.cpp)
add_lumina_widget_example(lumina_example_progressbar progressbar_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/ProgressBar.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_radiogroup radiogroup_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/RadioGroup.cpp)
add_lumina_widget_example(lumina_example_slider slider_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Slider.cpp)
add_lumina_widget_example(lumina_example_spinner spinner_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Spinner.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_switch switch_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Switch.cpp)
add_lumina_widget_example(lumina_example_table table_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Table.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_tabs tabs_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Tabs.cpp)
add_lumina_widget_example(lumina_example_tree tree_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Tree.cpp)
add_lumina_widget_example(lumina_example_stepper stepper_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Stepper.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_timeline timeline_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Timeline.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_glowbutton glow_button_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/GlowButton.cpp)
add_lumina_widget_example(lumina_example_gauge gauge_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Gauge.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Slider.cpp)
add_lumina_widget_example(lumina_example_rating rating_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Rating.cpp)
add_lumina_widget_example(lumina_example_breadcrumb breadcrumb_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Breadcrumb.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_calendar calendar_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Calendar.cpp)
add_lumina_widget_example(lumina_example_knob knob_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Knob.cpp)
add_lumina_widget_example(lumina_example_autocomplete autocomplete_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Autocomplete.cpp)
add_lumina_widget_example(lumina_example_fileupload fileupload_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/FileUpload.cpp)
add_lumina_widget_example(lumina_example_http_routes http_routes_example.cpp
    ${CMAKE_SOURCE_DIR}/src/layouts/Card.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/FileUpload.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Link.cpp)
add_lumina_widget_example(lumina_example_splitter splitter_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Splitter.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Slider.cpp)
add_lumina_widget_example(lumina_example_taginput taginput_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/TagInput.cpp)
add_lumina_widget_example(lumina_example_sortablelist sortablelist_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/SortableList.cpp)
add_lumina_widget_example(lumina_example_alert alert_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Alert.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_combobox combobox_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Combobox.cpp)
add_lumina_widget_example(lumina_example_responsive responsive_example.cpp
    ${CMAKE_SOURCE_DIR}/src/layouts/Responsive.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)
add_lumina_widget_example(lumina_example_server_stats server_stats_example.cpp
    ${CMAKE_SOURCE_DIR}/src/layouts/Card.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Table.cpp)
add_lumina_widget_example(lumina_example_textarea textarea_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/TextArea.cpp)
add_lumina_widget_example(lumina_example_textinput textinput_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/TextInput.cpp)
add_lumina_widget_example(lumina_example_timepicker timepicker_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/TimePicker.cpp)
add_lumina_widget_example(lumina_example_tooltip tooltip_example.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Tooltip.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp)

# The capstone: every widget above, together, in one running app -- see
# gallery_example.cpp's own doc comment for why it's the one file in this
# directory with no --style choice. Needs every widget's own source file,
# plus Card.cpp (the one layout none of the individual widget examples
# needed on their own).
add_lumina_widget_example(lumina_example_gallery gallery_example.cpp
    ${CMAKE_SOURCE_DIR}/src/layouts/Card.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Autocomplete.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Avatar.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Badge.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Breadcrumb.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Button.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Calendar.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Checkbox.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Chart.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Chip.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/ColorPicker.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/DatePicker.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Dialog.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Divider.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Expansion.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/FileUpload.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Gauge.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/GlowButton.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Image.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Knob.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Link.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/ListView.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/LiveChart.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/LogPanel.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Menu.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/NotificationCenter.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/NumberInput.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Picker.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/ProgressBar.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/RadioGroup.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Rating.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Slider.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Spinner.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Splitter.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Stepper.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Switch.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Table.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Tabs.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/TagInput.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/SortableList.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Alert.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Combobox.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/TextArea.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/TextInput.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Timeline.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/TimePicker.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Tooltip.cpp
    ${CMAKE_SOURCE_DIR}/src/widgets/Tree.cpp)
