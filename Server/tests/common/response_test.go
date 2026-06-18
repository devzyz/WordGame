package common_test

import (
	"encoding/json"
	"net/http"
	"net/http/httptest"
	"testing"

	common "wordgame/internal/common"
	apperr "wordgame/internal/common/error"

	"github.com/gin-gonic/gin"
)

/*
 * TestSuccessResponseShape验证成功响应结构
 * @param t 测试上下文
 */
func TestSuccessResponseShape(t *testing.T) {
	gin.SetMode(gin.TestMode)

	w := httptest.NewRecorder()
	c, _ := gin.CreateTestContext(w)

	common.Success(c, gin.H{
		"id":       1,
		"username": "tom",
	})

	if w.Code != http.StatusOK {
		t.Fatalf("http status = %d, want %d", w.Code, http.StatusOK)
	}

	var got common.Response
	if err := json.Unmarshal(w.Body.Bytes(), &got); err != nil {
		t.Fatalf("json.Unmarshal() error = %v", err)
	}

	if got.Code != int(apperr.CodeSuccess) {
		t.Fatalf("code = %v, want %d", got.Code, apperr.CodeSuccess)
	}
	if got.Message != apperr.CodeSuccess.Message() {
		t.Fatalf("message = %v, want %s", got.Message, apperr.CodeSuccess.Message())
	}

	data, ok := got.Data.(map[string]any)
	if !ok {
		t.Fatal("data should be object")
	}

	if data["id"] != float64(1) {
		t.Fatalf("data.id = %v, want 1", data["id"])
	}
	if data["username"] != "tom" {
		t.Fatalf("data.username = %v, want tom", data["username"])
	}
}

/*
 * TestFailureResponseShape验证失败响应结构
 * @param t 测试上下文
 */
func TestFailureResponseShape(t *testing.T) {
	gin.SetMode(gin.TestMode)

	w := httptest.NewRecorder()
	c, _ := gin.CreateTestContext(w)

	common.FailureError(c, apperr.ErrSystemUnauthorized)

	if w.Code != http.StatusOK {
		t.Fatalf("http status = %d, want %d", w.Code, http.StatusOK)
	}

	var got common.Response
	if err := json.Unmarshal(w.Body.Bytes(), &got); err != nil {
		t.Fatalf("json.Unmarshal() error = %v", err)
	}

	if got.Code != int(apperr.CodeSystemUnauthorized) {
		t.Fatalf("code = %v, want %d", got.Code, apperr.CodeSystemUnauthorized)
	}
	if got.Message != apperr.CodeSystemUnauthorized.Message() {
		t.Fatalf("message = %v, want %s", got.Message, apperr.CodeSystemUnauthorized.Message())
	}
	if got.Data != nil {
		t.Fatalf("data = %v, want nil", got.Data)
	}
}
