bool original_layout_migration(const Value& source) {
    static const auto definitions=list(read_one(R"LAXIS((
(defn layout-stock-legacy? (source)
  (let ((parsed (lxd-read source)))
    (if (if (car parsed) (eq? (at parsed 1) 'layout) false)
      (not (null? (filter (fn (known) (let ((other (host-layout-read known))) (if (car other) (layout-data-equal? (at parsed 3) (at other 1)) false)))
        (list layout-v12-source layout-v13-source layout-v15-source layout-v21-source layout-v221-source layout-v222-source layout-v238-source layout-v239-stock-source)))) false)))
(defn layout-migrate-stock (path)
  (if (member? path (host-files)) (if (layout-stock-legacy? (host-read path)) (host-write path layout-default-source) unit) unit))
    ))LAXIS"));
    return std::find(definitions.begin(),definitions.end(),source)!=definitions.end();
}
