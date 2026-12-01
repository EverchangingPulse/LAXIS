(defn node (kind weight role text event arg children)
    (list kind weight role text event arg children))

(defmacro define-container (name kind)
    `(defn ,name (weight children)
        (node ,kind weight "panel" "" "" "" children)))

(define-container col "col")
(define-container row "row")
(define-container scroll "scroll")
(define-container hscroll "hscroll")

(defn label (weight role text)
    (node "label" weight role text "" "" nil))

(defn button (weight role title event argument)
    (node "button" weight role title event argument nil))

(defn field (weight hint event)
    (node "field" weight "panel" hint event "" nil))

(defclass UiRequest () (title event))
(defclass UiChoiceRequest (UiRequest) (choices))
(defclass UiPromptRequest (UiRequest) (hint initial))
(defgeneric ui-request-data (request))

(defmethod ui-request-data ((request UiChoiceRequest))
    (list "choose" (slot request 'title) (slot request 'event) (slot request 'choices)))

(defmethod ui-request-data ((request UiPromptRequest))
    (list "prompt" (slot request 'title) (slot request 'hint) (slot request 'event) (slot request 'initial)))

(defn ui-choice (title event choices)
    (ui-request-data (new UiChoiceRequest title event choices)))

(defn ui-prompt (title hint event initial)
    (ui-request-data (new UiPromptRequest title event hint initial)))

(defn ui-selection-button (weight title event argument selected)
    (button weight (if selected "selected" "panel") title event argument))

(defmacro define-menu (name title event &body choices)
    `(defn ,name () (choose-action ,title ,event ',choices)))
