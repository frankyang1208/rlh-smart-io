// Shared JavaScript for relay configuration pages

// Initialize relay configuration functionality
function initializeRelayConfig() {
    // Get references to all radio buttons and the select element
    const radioControl1 = document.getElementById('control_radio1');
    const radioControl2 = document.getElementById('control_radio2');
    const radioControl3 = document.getElementById('control_radio3');
    const inputSelect = document.getElementById('input_select');
    const trapTypeSelectOn = document.querySelector('select[name="trap_type_select_on"]');
    const trapTypeSelectOff = document.querySelector('select[name="trap_type_select_off"]');
    
    // References to form elements
    const enableRelayTrapTriggerOn = document.getElementById('enable_trap_trigge_on');
    const snmpTrapAlarmOn = document.getElementById('snmp_trap_alarm_on');
    const snmpVersionSelectOn = document.getElementById('snmp_version_select_on');
    const snmpv1On = document.getElementById('snmpv1_on');
    const snmpv2On = document.getElementById('snmpv2_on');
    
    // Get reference to the specific_on input field (it's inside snmpv1_on div)
    const specificOnInput = document.querySelector('input[name="specific_on"]');
    const specificOnRow = specificOnInput ? specificOnInput.closest('.form-group.row') : null;
    
    // References to form elements for OFF section
    const enableRelayTrapTriggerOff = document.getElementById('enable_trap_trigge_off');
    const snmpTrapAlarmOff = document.getElementById('snmp_trap_alarm_off');
    const snmpVersionSelectOff = document.getElementById('snmp_version_select_off');
    const snmpv1Off = document.getElementById('snmpv1_off');
    const snmpv2Off = document.getElementById('snmpv2_off');
    
    // Get reference to the specific_off input field (it's inside snmpv1_off div)
    const specificOffInput = document.querySelector('input[name="specific_off"]');
    const specificOffRow = specificOffInput ? specificOffInput.closest('.form-group.row') : null;

    // Event Listener to toggle SNMP Trap Alarm section
    if (enableRelayTrapTriggerOn) {
        enableRelayTrapTriggerOn.addEventListener('change', () => {
            if (enableRelayTrapTriggerOn.checked) {
                snmpTrapAlarmOn.style.display = 'block';
                snmpVersionSelectOn.style.display = 'block';
                showSelectedSNMPVersionOn();
                updateSpecificOnVisibility();
            } else {
                snmpTrapAlarmOn.style.display = 'none';
                hideAllSNMPVersionsOn(); // Hide all specific version sections when disabled
            }
        });
    }
     
    // Event Listener to toggle specific SNMP version fields
    if (snmpVersionSelectOn) {
        snmpVersionSelectOn.addEventListener('change', () => {
            const selectedVersionOn = snmpVersionSelectOn.value;
            hideAllSNMPVersionsOn();
            if (selectedVersionOn === '0') {
                snmpv1On.style.display = 'block';
            }
            else  {
                snmpv2On.style.display = 'block';
            }
            updateSpecificOnVisibility();
            updateSnmpv2OnVisibility(); // Update snmpv2_on visibility when version changes
        });
    }
     
    // Event Listener to toggle SNMPv2 section based on trap type for ON
    if (trapTypeSelectOn) {
        trapTypeSelectOn.addEventListener('change', () => {
            updateSnmpv2OnVisibility(); // Update snmpv2_on visibility when trap type changes
            updateSpecificOnVisibility();
        });
    }
     
    // Function to update snmpv2_on visibility
    function updateSnmpv2OnVisibility() {
        if (!snmpv2On || !snmpVersionSelectOn || !trapTypeSelectOn) return;
        
        const selectedVersionOn = snmpVersionSelectOn.value;
        const selectedTrapType = trapTypeSelectOn.value;
         
        // Show snmpv2_on only when:
        // - SNMP version is v2c/v3 (1) AND
        // - Trap type is Enterprise Specific (6)
        if (selectedVersionOn === '1' && selectedTrapType === '6') {
            snmpv2On.style.display = 'block';
        } else {
            snmpv2On.style.display = 'none';
        }
    }
     
    // Function to update specific_on visibility
    function updateSpecificOnVisibility() {
        if (!specificOnRow) return;
         
        const selectedVersionOn = snmpVersionSelectOn.value;
        const selectedTrapType = trapTypeSelectOn.value;
         
        // Show specific_on only when:
        // - SNMP version is v1 (0) AND
        // - Trap type is Enterprise Specific (6)
        if (selectedVersionOn === '0' && selectedTrapType === '6') {
            specificOnRow.style.display = 'flex'; // or 'block' depending on your layout
        } else {
            specificOnRow.style.display = 'none';
        }
    }
     
    // Show the section corresponding to the selected SNMP version for ON
    function showSelectedSNMPVersionOn() {
        hideAllSNMPVersionsOn(); // Hide all sections first
        const selectedVersionOn = snmpVersionSelectOn.value;
        const selectedTrapType = trapTypeSelectOn.value;
         
        if (selectedVersionOn === '0') {
            snmpv1On.style.display = 'block';
        } else {
            // For SNMPv2c/v3, only show snmpv2_on if trap type is Enterprise Specific (6)
            if (selectedTrapType === '6') {
                snmpv2On.style.display = 'block';
            }
        }
        updateSpecificOnVisibility();
        updateSnmpv2OnVisibility();
    }
     
    // Helper function to hide all SNMP version sections for ON
    function hideAllSNMPVersionsOn() {
        if (snmpv1On) snmpv1On.style.display = 'none';
        if (snmpv2On) snmpv2On.style.display = 'none';
    }
     
    // Event Listener to toggle SNMP Trap Alarm section for OFF
    if (enableRelayTrapTriggerOff) {
        enableRelayTrapTriggerOff.addEventListener('change', () => {
            if (enableRelayTrapTriggerOff.checked) {
                snmpTrapAlarmOff.style.display = 'block';
                snmpVersionSelectOff.style.display = 'block';
                showSelectedSNMPVersionOff();
                updateSpecificOffVisibility();
            } else {
                snmpTrapAlarmOff.style.display = 'none';
                hideAllSNMPVersionsOff(); // Hide all specific version sections when disabled
            }
        });
    }
     
    // Event Listener to toggle specific SNMP version fields for OFF
    if (snmpVersionSelectOff) {
        snmpVersionSelectOff.addEventListener('change', () => {
            const selectedVersionOff = snmpVersionSelectOff.value;
            hideAllSNMPVersionsOff();
            if (selectedVersionOff === '0') {
                snmpv1Off.style.display = 'block';
            } else {
                snmpv2Off.style.display = 'block';
            }
            updateSpecificOffVisibility();
            updateSnmpv2OffVisibility(); // Update snmpv2_off visibility when version changes
        });
    }
     
    // Event Listener to toggle SNMPv2 section based on trap type for OFF
    if (trapTypeSelectOff) {
        trapTypeSelectOff.addEventListener('change', () => {
            updateSnmpv2OffVisibility(); // Update snmpv2_off visibility when trap type changes
            updateSpecificOffVisibility();
        });
    }
     
    // Function to update snmpv2_off visibility
    function updateSnmpv2OffVisibility() {
        if (!snmpv2Off || !snmpVersionSelectOff || !trapTypeSelectOff) return;
        
        const selectedVersionOff = snmpVersionSelectOff.value;
        const selectedTrapType = trapTypeSelectOff.value;
         
        // Show snmpv2_off only when:
        // - SNMP version is v2c/v3 (1) AND
        // - Trap type is Enterprise Specific (6)
        if (selectedVersionOff === '1' && selectedTrapType === '6') {
            snmpv2Off.style.display = 'block';
        } else {
            snmpv2Off.style.display = 'none';
        }
    }
     
    // Function to update specific_off visibility
    function updateSpecificOffVisibility() {
        if (!specificOffRow) return;
         
        const selectedVersionOff = snmpVersionSelectOff.value;
        const selectedTrapType = trapTypeSelectOff.value;
         
        // Show specific_off only when:
        // - SNMP version is v1 (0) AND
        // - Trap type is Enterprise Specific (6)
        if (selectedVersionOff === '0' && selectedTrapType === '6') {
            specificOffRow.style.display = 'flex'; // or 'block' depending on your layout
        } else {
            specificOffRow.style.display = 'none';
        }
    }
     
    // Show the section corresponding to the selected SNMP version for OFF
    function showSelectedSNMPVersionOff() {
        hideAllSNMPVersionsOff(); // Hide all sections first
        const selectedVersionOff = snmpVersionSelectOff.value;
        const selectedTrapType = trapTypeSelectOff.value;
         
        if (selectedVersionOff === '0') {
            snmpv1Off.style.display = 'block';
        } else {
            // For SNMPv2c/v3, only show snmpv2_off if trap type is Enterprise Specific (6)
            if (selectedTrapType === '6') {
                snmpv2Off.style.display = 'block';
            }
        }
        updateSpecificOffVisibility();
        updateSnmpv2OffVisibility();
    }
     
    // Helper function to hide all SNMP version sections for OFF
    function hideAllSNMPVersionsOff() {
        if (snmpv1Off) snmpv1Off.style.display = 'none';
        if (snmpv2Off) snmpv2Off.style.display = 'none';
    }
     
    // Function to enable or disable the select element based on the selected radio button
    function toggleSelect() {
        if (inputSelect && radioControl3) {
            inputSelect.disabled = !radioControl3.checked;
        }
    }

    // Add event listeners to all radio buttons
    if (radioControl1) radioControl1.addEventListener('change', toggleSelect);
    if (radioControl2) radioControl2.addEventListener('change', toggleSelect);
    if (radioControl3) radioControl3.addEventListener('change', toggleSelect);

    // Initialize the state on page load
    toggleSelect();
    
    if (enableRelayTrapTriggerOn) {
        if (enableRelayTrapTriggerOn.checked) {
            snmpTrapAlarmOn.style.display = 'block';
        } else {
            snmpTrapAlarmOn.style.display = 'none';
        }
        // Trigger version change to set the correct section for ON
        if (snmpVersionSelectOn) snmpVersionSelectOn.dispatchEvent(new Event('change'));
        // Trigger trap type change to set initial state for ON
        if (trapTypeSelectOn) trapTypeSelectOn.dispatchEvent(new Event('change'));
    }
    
    if (enableRelayTrapTriggerOff) {
        if (enableRelayTrapTriggerOff.checked) {
            snmpTrapAlarmOff.style.display = 'block';
        } else {
            snmpTrapAlarmOff.style.display = 'none';
        }
        // Trigger version change to set the correct section for OFF
        if (snmpVersionSelectOff) snmpVersionSelectOff.dispatchEvent(new Event('change'));
        // Trigger trap type change to set initial state for OFF
        if (trapTypeSelectOff) trapTypeSelectOff.dispatchEvent(new Event('change'));
    }
}

// Initialize when DOM is loaded
document.addEventListener('DOMContentLoaded', initializeRelayConfig);