/*
 * Native unit tests for the MQTT reconnect logic in mqttCyclic().
 *
 * What is decided here: when connect() is called, and when a connect attempt
 * counts as wedged so that the client is forced down. Both are timing over
 * millis() and a flag the AsyncTCP task clears, and the failure mode is quiet:
 * the stall check used to fire after every ordinary disconnect that followed a
 * session longer than 30 s, which nothing but the device log ever showed.
 *
 * Also covered: what onMqttDisconnect() hands to loop() for the log, since the
 * callback runs on the AsyncTCP task and must not format or log anything there.
 *
 * The test plays the broker and the AsyncTCP task: it flips the fake client's
 * connected state and calls the callbacks mqtt.cpp registered, in the order the
 * real client would.
 *
 * What is NOT covered: the real AsyncMqttClient and AsyncTCP state machines,
 * the broker, and the cross-task timing of the callbacks. Those need hardware.
 */

#include <unity.h>

#include <LittleFS.h>
#include <basics.h>
#include <jarolift.h>
#include <shutterPos.h>

/* T E S T   D O U B L E S ****************************************************/

FakeLittleFS LittleFS;
uint32_t testMillis = 0;
bool testLogEcho = false;
int testPinMode[64] = {0};
s_logdata logData;
s_wifi wifi;
s_eth eth;
FakeEsp ESP;

s_config config;
bool setupMode = false;

// Everything below is linked by mqtt.cpp but not reached by these tests.
bool cmdQueuePushMqtt(const char *topic, const char *payload, size_t len) {
  (void)topic;
  (void)payload;
  (void)len;
  return true;
}
void cmdQueueCountDrop(const char *reason) { (void)reason; }
void setLogLevel(uint8_t level) { (void)level; }
void sendWiFiInfo() {}
void jaroCmd(JaroCmdType type, uint8_t channel) {
  (void)type;
  (void)channel;
}
void jaroCmd(JaroCmdGrpType type, uint16_t group_mask) {
  (void)type;
  (void)group_mask;
}
void jaroCmd(JaroCmdSrvType type, uint8_t channel) {
  (void)type;
  (void)channel;
}
void mqttDiscoverySetup(bool reset) { (void)reset; }
bool shutterPosSetTarget(uint8_t channel, uint8_t targetPct) {
  (void)channel;
  (void)targetPct;
  return true;
}
bool shutterCalibStart(uint8_t channel, bool downwards) {
  (void)channel;
  (void)downwards;
  return true;
}
uint32_t shutterCalibFinish(uint8_t channel) {
  (void)channel;
  return 0;
}
void shutterCalibAbort(uint8_t channel) { (void)channel; }

// The module under test is compiled straight into this translation unit so the
// test binary does not have to link the rest of the firmware - and so setUp()
// can put its file-local state back to what a fresh boot has.
#include "../../lib/muTimer/src/muTimer.cpp"

#include "../../src/mqtt.cpp"

/* H E L P E R S **************************************************************/

// loop() passes for `ms` milliseconds, one every `step`
static void runFor(uint32_t ms, uint32_t step = 100) {
  for (uint32_t t = 0; t < ms; t += step) {
    mqttCyclic();
    testMillis += step;
  }
}

static void brokerAccepts() {
  fakeMqttConnecting() = false;
  fakeMqttConnected() = true;
  mqtt_client.connectCb(false);
}

static void connectionEnds(AsyncMqttClientDisconnectReason reason = AsyncMqttClientDisconnectReason::TCP_DISCONNECTED) {
  fakeMqttConnecting() = false;
  fakeMqttConnected() = false;
  mqtt_client.disconnectCb(reason);
}

void setUp(void) {
  memset((void *)&config, 0, sizeof(config));
  snprintf(config.mqtt.topic, sizeof(config.mqtt.topic), "test/jaro");
  config.mqtt.enable = true;

  wifi.connected = true;
  eth.connected = false;
  fakeMqttReset();
  fakeMqttConnected() = false;
  testMillis = 1000;

  // what mqtt.cpp holds from boot
  setupDone = false;
  bootUpMsgDone = false;
  mqttFirstAttempt = true;
  mqttConnectPending = false;
  mqttRetryDelay = MQTT_RECONNECT;
  mqttAttemptMs = 0;
  mqttReconnectTimer = muTimer();
  snprintf(lastError, sizeof(lastError), "---");
  mqttDisconnectCount = 0;
  mqttSessionUp = false;
  mqttLastHadSession = false;
  mqttLastSessionMs = 0;
}

void tearDown(void) {}

/* T E S T S ******************************************************************/

static void test_the_first_attempt_is_made_as_soon_as_the_network_is_up() {
  mqttCyclic();
  TEST_ASSERT_EQUAL_INT(1, fakeMqttConnectCalls());
  TEST_ASSERT_EQUAL_INT(0, fakeMqttForcedDisconnects());
}

// The regression. The stall check measured the age of the last connect() call,
// which a successful connect never updates, so after any session longer than
// 30 s it forced a disconnect and logged "did not resolve" on the first retry.
//
// When that retry runs differs between the first session after boot and every
// later one, and the test covers both. The reconnect timer is not evaluated
// while connected. After boot it has never seen its input go true, so the first
// disconnect starts it and the retry waits MQTT_RECONNECT. From then on its
// input stays true and its delay ran out long ago, so the retry runs on the
// next loop() pass - which is why the warning on the device landed at the same
// moment Home Assistant reported the entities unavailable.
static void test_a_disconnect_after_a_long_session_is_not_taken_for_a_stall() {
  mqttCyclic();
  brokerAccepts();
  runFor(3600UL * 1000UL, 1000);

  connectionEnds();
  runFor(MQTT_RECONNECT + 1000);
  TEST_ASSERT_EQUAL_INT_MESSAGE(2, fakeMqttConnectCalls(), "first session: one retry after MQTT_RECONNECT");
  TEST_ASSERT_EQUAL_INT_MESSAGE(0, fakeMqttForcedDisconnects(), "first session: an ended session is not a wedged attempt");

  brokerAccepts();
  runFor(3600UL * 1000UL, 1000);

  connectionEnds();
  mqttCyclic();
  TEST_ASSERT_EQUAL_INT_MESSAGE(3, fakeMqttConnectCalls(), "later sessions: the retry runs at once");
  TEST_ASSERT_EQUAL_INT_MESSAGE(0, fakeMqttForcedDisconnects(), "later sessions: an ended session is not a wedged attempt");
}

// Each attempt here is refused - the callback arrives - so none is pending when
// the next one starts, however far apart the backoff spreads them.
static void test_refused_attempts_are_never_taken_for_a_stall() {
  int seen = 0;
  for (uint32_t t = 0; t < 600UL * 1000UL; t += 100) {
    mqttCyclic();
    if (fakeMqttConnectCalls() != seen) {
      seen = fakeMqttConnectCalls();
      testMillis += 500; // the refusal takes a moment
      connectionEnds();
    }
    testMillis += 100;
  }

  TEST_ASSERT_TRUE_MESSAGE(fakeMqttConnectCalls() >= 5, "the backoff kept retrying");
  TEST_ASSERT_EQUAL_INT(0, fakeMqttForcedDisconnects());
}

// The case the check exists for: AsyncClient::connect() failed without a
// callback, and the client sits in CONNECTING, ignoring every connect() until
// something forces it down. No callback ever arrives here. The retries at 10 s
// and 30 s restamp the attempt time, so it is the one at 70 s that finds the
// last call older than MQTT_CONNECT_STALL.
static void test_an_attempt_that_never_resolves_is_forced_down() {
  mqttCyclic();
  runFor(35UL * 1000UL);
  TEST_ASSERT_EQUAL_INT_MESSAGE(0, fakeMqttForcedDisconnects(), "the retries at 10 s and 30 s do not force it");
  TEST_ASSERT_EQUAL_INT_MESSAGE(1, fakeMqttAttempts(), "and the client ignored their connect()");

  runFor(40UL * 1000UL);
  TEST_ASSERT_EQUAL_INT_MESSAGE(1, fakeMqttForcedDisconnects(), "the retry at 70 s forces it down");
  TEST_ASSERT_EQUAL_INT_MESSAGE(2, fakeMqttAttempts(), "and starts a new attempt");
}

/* D I S C O N N E C T   R E P O R T I N G ************************************/

// onMqttDisconnect() runs on the AsyncTCP task and only records. The text the
// WebUI shows is written by loop(), which is also the only task that reads it.
static void test_the_reason_is_formatted_in_loop_not_in_the_callback() {
  mqttCyclic();
  connectionEnds(AsyncMqttClientDisconnectReason::MQTT_NOT_AUTHORIZED);
  TEST_ASSERT_EQUAL_STRING_MESSAGE("---", mqttGetLastError(), "the callback must not write the shared string");

  mqttCyclic();
  TEST_ASSERT_EQUAL_STRING("MQTT NOT AUTHORIZED", mqttGetLastError());
}

// With loop() blocked - a radio command takes seconds - several events can pile
// up. The last one is reported and the count is consumed.
static void test_the_last_of_several_disconnects_is_reported_once() {
  mqttCyclic();
  connectionEnds(AsyncMqttClientDisconnectReason::MQTT_SERVER_UNAVAILABLE);
  connectionEnds(AsyncMqttClientDisconnectReason::TCP_DISCONNECTED);

  mqttCyclic();
  TEST_ASSERT_EQUAL_STRING("TCP DISCONNECTED", mqttGetLastError());
  TEST_ASSERT_EQUAL_UINT32(0, mqttDisconnectCount);
}

// The log line says whether a session ended or an attempt failed, and how long
// the session had lasted - the part that tells a keepalive drop on a live link
// from a broker that refuses the connection.
static void test_a_disconnect_records_whether_and_how_long_a_session_ran() {
  mqttCyclic();
  connectionEnds();
  TEST_ASSERT_FALSE_MESSAGE(mqttLastHadSession, "a refused attempt ended no session");

  runFor(MQTT_RECONNECT + 1000);
  brokerAccepts();
  testMillis += 3600UL * 1000UL;
  connectionEnds();
  TEST_ASSERT_TRUE_MESSAGE(mqttLastHadSession, "an accepted connection is a session");
  TEST_ASSERT_EQUAL_UINT32(3600UL * 1000UL, mqttLastSessionMs);
}

int main(int, char **) {
  UNITY_BEGIN();

  RUN_TEST(test_the_first_attempt_is_made_as_soon_as_the_network_is_up);
  RUN_TEST(test_a_disconnect_after_a_long_session_is_not_taken_for_a_stall);
  RUN_TEST(test_refused_attempts_are_never_taken_for_a_stall);
  RUN_TEST(test_an_attempt_that_never_resolves_is_forced_down);

  RUN_TEST(test_the_reason_is_formatted_in_loop_not_in_the_callback);
  RUN_TEST(test_the_last_of_several_disconnects_is_reported_once);
  RUN_TEST(test_a_disconnect_records_whether_and_how_long_a_session_ran);

  return UNITY_END();
}
