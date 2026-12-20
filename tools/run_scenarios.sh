#!/bin/bash
# Runs the toolkit through every module with scripted input and saves each
# transcript to out/NN_name.txt (input is echoed by the toolkit when piped).
cd ~/OSProject || exit 1
rm -rf StudentRecords backup reports docs toolkit_log.txt student*.txt notes.txt out
mkdir -p out
run() {  # run <name> <input>
    printf '%b' "$2" | ./toolkit > "out/$1.txt" 2>&1
    echo "done $1"
}
run 01_main_menu_validation   "abc\n12\n\n9\n"
run 02_system_information     "1\n\n9\n"
run 03_running_processes      "2\n1\n\n9\n"
run 04_process_ids            "2\n3\n\n9\n"
( sleep 900 & echo $! > /tmp/testpid )   # orphaned sleep, reaped by init
P=$(cat /tmp/testpid)
run 05_search_terminate       "2\n2\nsleep\n\n2\n4\n$P\ny\n\n2\n4\n99999\n\n2\n2\nfirefox\n\n9\n"
run 06_file_create_copy       "3\n1\nstudent.txt\nRollNo CS-001 - Operating Systems project file\n\n3\n2\ndocs\n\n3\n1\nstudent.txt\n\n3\n3\nstudent.txt\nstudent_copy.txt\n\n3\n4\nstudent_copy.txt\ndocs/student_moved.txt\n\n9\n"
run 07_file_list_info_delete  "3\n6\n.\n\n3\n7\nstudent.txt\n\n3\n5\ndocs/student_moved.txt\ny\n\n3\n5\nmissing.txt\n\n3\n1\n/etc/passwd\n\n9\n"
run 08_fork_two_children      "4\n2\n\n9\n"
run 09_fork_four_children     "4\n4\n\n9\n"
run 10_exec_execl             "5\n1\n\n9\n"
run 11_exec_execlp_execv      "5\n2\n\n5\n3\n\n9\n"
run 12_exec_helper_custom     "5\n4\n\n5\n5\nuname -a\n\n9\n"
run 13_exec_failure           "5\n6\n\n9\n"
run 14_exit_and_wait          "6\n1\n\n9\n"
run 15_waitpid_sync           "6\n2\n0\n\n6\n2\n7\n\n9\n"
run 16_orphan                 "6\n3\n\n9\n"
run 17_zombie                 "6\n4\n\n9\n"
run 18_termination_explained  "6\n5\n\n9\n"
run 19_permissions_change     "7\n1\nstudent.txt\n\n7\n2\nstudent.txt\n999\n755\n\n7\n3\nstudent.txt\n3\n\n7\n2\nnofile.txt\n\n9\n"
run 20_permissions_explain    "7\n4\n\n9\n"
run 21_health_report          "8\n1\n\n9\n"
run 22_automatic_backup       "8\n2\nstudent.txt notes_missing.txt\n\n9\n"
( sleep 600 & ) ; sleep 0.2
run 23_process_status_search  "8\n3\nsleep\n\n9\n"
run 24_permission_analyzer    "7\n2\nstudent.txt\n644\n\n8\n5\nstudent.txt\n\n9\n"
run 25_resource_warning       "8\n6\n80\n\n8\n6\n5\n\n9\n"
run 26_multiple_children      "8\n7\n\n9\n"
run 27_integration_challenge  "8\n8\n\n9\n"
run 28_integration_verify     "3\n6\nStudentRecords\n\n3\n6\nbackup\n\n9\n"
run 29_execution_log          "8\n4\n\n9\n"
pkill -x sleep 2>/dev/null
echo ALL DONE
