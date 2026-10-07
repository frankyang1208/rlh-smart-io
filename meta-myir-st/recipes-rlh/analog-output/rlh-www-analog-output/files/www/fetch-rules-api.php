<?php

require '_assets/includes/db-connection-include.php';

header('Content-Type: application/json');

$con = mysqli_connect(
    $DATABASE_HOST,
    $DATABASE_USER,
    $DATABASE_PASS,
    $DATABASE_NAME
);

if (mysqli_connect_errno()) {
    http_response_code(500);
    echo json_encode([
        "success" => false,
        "error" => "Database connection failed"
    ]);
    exit();
}

$outputFilter = isset($_GET['output_id'])
    ? intval($_GET['output_id'])
    : null;

$enabledFilter = isset($_GET['enabled'])
    ? intval($_GET['enabled'])
    : null;

$protocolFilter = isset($_GET['protocol'])
    ? mysqli_real_escape_string($con, $_GET['protocol'])
    : null;

$sql = "
SELECT
    r.id AS rule_id,
    r.output_id,
    r.source_protocol,
    r.logic_operator,
    r.action,
    r.action_value,
    r.priority,
    r.is_enabled,
    r.cooldown_seconds,
    r.last_triggered_at,

    c.id AS condition_id,
    c.protocol,
    c.field_path,
    c.operator,
    c.value,
    c.data_type

FROM cle_rules r

LEFT JOIN cle_conditions c
    ON r.id = c.rule_id

WHERE 1=1
";

if ($outputFilter !== null) {
    $sql .= " AND r.output_id = {$outputFilter}";
}

if ($enabledFilter !== null) {
    $sql .= " AND r.is_enabled = {$enabledFilter}";
}

if ($protocolFilter !== null) {
    $sql .= " AND r.source_protocol = '{$protocolFilter}'";
}

$sql .= "
ORDER BY
    r.output_id ASC,
    r.priority DESC,
    r.id ASC,
    c.id ASC
";

$result = mysqli_query($con, $sql);

if (!$result) {
    http_response_code(500);
    echo json_encode([
        "success" => false,
        "error" => mysqli_error($con)
    ]);
    exit();
}

$outputs = array();

while ($row = mysqli_fetch_assoc($result)) {

    $outputId = intval($row['output_id']);
    $ruleId   = intval($row['rule_id']);

    if (!isset($outputs[$outputId])) {

        $outputs[$outputId] = array(
            "output_id" => $outputId,
            "rules" => array()
        );
    }

    if (!isset($outputs[$outputId]['rules'][$ruleId])) {

        $outputs[$outputId]['rules'][$ruleId] = array(
            "rule_id" => $ruleId,
            "source_protocol" => $row['source_protocol'],
            "logic_operator" => $row['logic_operator'],
            "action" => $row['action'],
            "action_value" => $row['action_value'],
            "priority" => intval($row['priority']),
            "is_enabled" => boolval($row['is_enabled']),
            "cooldown_seconds" => intval($row['cooldown_seconds']),
            "last_triggered_at" => $row['last_triggered_at'],
            "conditions" => array()
        );
    }

    if ($row['condition_id'] !== null) {

        $outputs[$outputId]['rules'][$ruleId]['conditions'][] = array(
            "condition_id" => intval($row['condition_id']),
            "protocol" => $row['protocol'],
            "field_path" => $row['field_path'],
            "operator" => $row['operator'],
            "value" => $row['value'],
            "data_type" => $row['data_type']
        );
    }
}

$response = array(
    "success" => true,
    "outputs" => array()
);

foreach ($outputs as $output) {

    $output['rules'] = array_values($output['rules']);

    $response['outputs'][] = $output;
}

echo json_encode($response, JSON_PRETTY_PRINT);

mysqli_close($con);

?>