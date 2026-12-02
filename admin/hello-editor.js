/* Hello campaign editor integration with Geeklog's AdvancedEditor API. */
(function () {
    'use strict';

    function init() {
        var field = document.getElementById('message_html');
        var form = document.getElementById('mailusers');
        if (!field || !form || field.getAttribute('data-hello-editor-started') === '1') {
            return;
        }

        var sync;
        try {
            if (typeof AdvancedEditor !== 'undefined' &&
                typeof geeklogEditorName !== 'undefined' &&
                AdvancedEditor.api && AdvancedEditor.api[geeklogEditorName]) {
                AdvancedEditor.newEditor({
                    TextareaId: [{plain: 'message_html', advanced: 'message_html'}],
                    toolbar: 1
                });
                sync = function () {
                    AdvancedEditor.set_postcontent();
                };
            } else if (field.getAttribute('data-hello-legacy-editor') === '1' &&
                typeof CKEDITOR !== 'undefined') {
                var editor = CKEDITOR.replace('message_html', {
                    toolbar: 'toolbar1',
                    height: 500
                });
                sync = function () {
                    if (editor && editor.status === 'ready') {
                        field.value = editor.getData();
                    }
                };
            }
        } catch (error) {
            // Keep the original textarea usable if initialization fails.
            if (window.console && console.error) {
                console.error('Hello advanced editor initialization failed', error);
            }
            return;
        }

        if (sync) {
            field.setAttribute('data-hello-editor-started', '1');
            form.addEventListener('submit', function (event) {
                try {
                    sync();
                } catch (error) {
                    // Do not queue a campaign if its edited content cannot be read.
                    event.preventDefault();
                    if (window.console && console.error) {
                        console.error('Hello advanced editor synchronization failed', error);
                    }
                }
            });
        }
    }

    // Unlike a jQuery load handler, this also works when scripts load late.
    if (document.readyState === 'complete') {
        init();
    } else {
        window.addEventListener('load', init);
    }
}());
